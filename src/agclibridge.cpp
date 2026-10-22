#include "agclibridge.h"

#include "netenv.h"

#include <QApplication>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QQuickTextDocument>
#include <QSettings>
#include <QStandardPaths>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextImageFormat>
#include <QUrl>
#include <algorithm>
#include <functional>

namespace {
constexpr int kMaxConcurrent = 4;
constexpr int kDefaultLimit = 100;
constexpr int kMaxAggregateRepos = 60;
const QSet<QString> kImageExtensions = {QStringLiteral("png"), QStringLiteral("jpg"),
                                        QStringLiteral("jpeg"), QStringLiteral("gif"),
                                        QStringLiteral("webp"), QStringLiteral("bmp")};

// Writes decoded image bytes to the cache directory for QML Image previews,
// named by content hash so repeat opens of unchanged files skip the write.
QString cacheImagePreview(const QByteArray &data, const QString &ext)
{
    const QString sha = QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex());
    QDir dir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
             + QStringLiteral("/preview"));
    if (!dir.mkpath(QStringLiteral(".")))
        return QString();
    const QString path = dir.filePath(sha + QLatin1Char('.') + ext);
    const QFileInfo existing(path);
    if (existing.isFile() && existing.size() == data.size())
        return path;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QString();
    file.write(data);
    return path;
}
}

AgCliBridge::AgCliBridge(QObject *parent)
    : QObject(parent)
{
    m_customPath = QSettings().value(QStringLiteral("cli/customPath")).toString().trimmed();
    recheck();
}

bool AgCliBridge::available() const { return m_available; }
QString AgCliBridge::version() const { return m_version; }
QString AgCliBridge::cliPath() const { return m_cliPath; }
bool AgCliBridge::authOk() const { return m_authOk; }
QString AgCliBridge::authMessage() const { return m_authMessage; }
QString AgCliBridge::account() const { return m_account; }
bool AgCliBridge::busy() const { return m_active > 0; }

void AgCliBridge::recheck()
{
    enqueue(Op::Detect, {QStringLiteral("version"), QStringLiteral("--json")});
}

void AgCliBridge::setCustomCliPath(const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        if (m_customPath.isEmpty())
            return;
        m_customPath.clear();
        QSettings().remove(QStringLiteral("cli/customPath"));
        recheck();
        return;
    }
    const QFileInfo info(trimmed);
    if (!info.isFile() || !info.isExecutable()) {
        emit errorOccurred(opName(Op::Detect), tr("The selected file is not an executable ag-cli."));
        return;
    }
    m_customPath = info.absoluteFilePath();
    QSettings().setValue(QStringLiteral("cli/customPath"), m_customPath);
    recheck();
}

QString AgCliBridge::pickCliExecutable()
{
    // Modal native file dialog; runs its own event loop so the UI stays live.
    const QString path = QFileDialog::getOpenFileName(QApplication::activeWindow(),
                                                      tr("Select ag-cli executable"),
                                                      QString(),
                                                      tr("All files (*)"));
    return path;
}

bool AgCliBridge::localPathExists(const QString &path) const
{
    return !path.isEmpty() && QFileInfo(path).isDir();
}

QString AgCliBridge::pickLocalRepoDir()
{
    return QFileDialog::getExistingDirectory(QApplication::activeWindow(),
                                             tr("Select local repository folder"),
                                             QDir::homePath());
}

// Returns the "owner/repo" tail of a remote URL, tolerating https/ssh/scp forms
// and a trailing ".git", or an empty string when the URL cannot be parsed.
static QString normalizedRepoTail(const QString &url)
{
    QString norm = url.trimmed();
    const QStringList schemes = {QStringLiteral("https://"), QStringLiteral("http://"),
                                 QStringLiteral("ssh://"), QStringLiteral("git://")};
    for (const QString &scheme : schemes) {
        if (norm.startsWith(scheme)) {
            norm.remove(0, scheme.size());
            break;
        }
    }
    if (norm.contains(QLatin1Char(':')))
        norm = norm.section(QLatin1Char(':'), -1); // scp syntax: git@host:owner/repo
    if (norm.endsWith(QLatin1String(".git")))
        norm.chop(4);
    return norm;
}

void AgCliBridge::linkLocalPath(const QString &repoFullName, const QString &path)
{
    const QString dir = path.trimmed();
    if (dir.isEmpty() || !QFileInfo(dir).isDir()) {
        emit localPathLinked(repoFullName, false, tr("The selected folder is not a clone of %1.").arg(repoFullName));
        return;
    }

    QProcess proc;
    proc.start(QStringLiteral("git"), {QStringLiteral("-C"), dir, QStringLiteral("remote"),
                                       QStringLiteral("get-url"), QStringLiteral("origin")});
    QString url;
    if (proc.waitForStarted(2000) && proc.waitForFinished(5000) && proc.exitCode() == 0)
        url = QString::fromUtf8(proc.readAllStandardOutput()).trimmed();

    const QString tail = normalizedRepoTail(url);
    if (tail.isEmpty() || !tail.endsWith(repoFullName)) {
        emit localPathLinked(repoFullName, false,
                             tr("The selected folder is not a clone of %1.").arg(repoFullName));
        return;
    }

    rememberLocalPath(repoFullName, dir);
    emit localPathLinked(repoFullName, true, dir);
}

void AgCliBridge::refreshAuth()
{
    enqueue(Op::Auth, {QStringLiteral("auth"), QStringLiteral("status"), QStringLiteral("--json")});
}

void AgCliBridge::login()
{
    enqueue(Op::Login, {QStringLiteral("auth"), QStringLiteral("login")});
}

void AgCliBridge::loginWithToken(const QString &token)
{
    const QString trimmed = token.trimmed();
    if (trimmed.isEmpty()) {
        emit loginFinished(false, tr("No token provided."));
        return;
    }
    Job job;
    job.op = Op::Login;
    job.args = QStringList{QStringLiteral("auth"), QStringLiteral("login"), QStringLiteral("--with-token")};
    job.stdinData = trimmed;
    m_pending.enqueue(job);
    startNext();
}

void AgCliBridge::cancelLogin()
{
    const auto running = m_running;
    for (QProcess *proc : running) {
        if (static_cast<Op>(proc->property("op").toInt()) == Op::Login)
            proc->kill();
    }
}

void AgCliBridge::logout()
{
    enqueue(Op::Logout, {QStringLiteral("auth"), QStringLiteral("logout")});
}

void AgCliBridge::listRepos(int limit)
{
    enqueue(Op::Repos, {QStringLiteral("repo"), QStringLiteral("list"),
                        QStringLiteral("--limit"), QString::number(limit > 0 ? limit : kDefaultLimit),
                        QStringLiteral("--json")});
}

void AgCliBridge::searchRepos(const QString &query)
{
    enqueue(Op::Search, {QStringLiteral("search"), QStringLiteral("repositories"), query,
                         QStringLiteral("--json")});
}

void AgCliBridge::listStarred(int limit)
{
    enqueue(Op::Starred, {QStringLiteral("user"), QStringLiteral("starred"),
                          QStringLiteral("--limit"), QString::number(limit > 0 ? limit : kDefaultLimit),
                          QStringLiteral("--json")});
}

void AgCliBridge::listWatching(int limit)
{
    enqueue(Op::Watching, {QStringLiteral("user"), QStringLiteral("watching"),
                           QStringLiteral("--limit"), QString::number(limit > 0 ? limit : kDefaultLimit),
                           QStringLiteral("--json")});
}

void AgCliBridge::viewRepo(const QString &repo)
{
    enqueue(Op::ViewRepo, {QStringLiteral("repo"), QStringLiteral("view"), repo,
                           QStringLiteral("--json")});
}

void AgCliBridge::listPullRequests(const QString &repo, const QString &state)
{
    enqueue(Op::PullRequests, {QStringLiteral("pr"), QStringLiteral("list"), repo,
                               QStringLiteral("--state"), state.isEmpty() ? QStringLiteral("open") : state,
                               QStringLiteral("--limit"), QString::number(kDefaultLimit),
                               QStringLiteral("--json")});
}

void AgCliBridge::listIssues(const QString &repo, const QString &state)
{
    enqueue(Op::Issues, {QStringLiteral("issue"), QStringLiteral("list"), repo,
                         QStringLiteral("--state"), state.isEmpty() ? QStringLiteral("open") : state,
                         QStringLiteral("--limit"), QString::number(kDefaultLimit),
                         QStringLiteral("--json")});
}

void AgCliBridge::listBranches(const QString &repo)
{
    enqueue(Op::Branches, {QStringLiteral("branch"), QStringLiteral("list"), repo, QStringLiteral("--json")});
}

void AgCliBridge::listCommits(const QString &repo)
{
    enqueue(Op::Commits, {QStringLiteral("commit"), QStringLiteral("list"), repo, QStringLiteral("--json")});
}

void AgCliBridge::listReleases(const QString &repo)
{
    enqueue(Op::Releases, {QStringLiteral("release"), QStringLiteral("list"), repo, QStringLiteral("--json")});
}

void AgCliBridge::listNotifications(const QString &ownerRepo)
{
    // The CLI requires an explicit owner/repo (it only falls back to the
    // current directory's git repository, which the desktop app cannot rely
    // on), so the caller always supplies one.
    enqueue(Op::Notifications, {QStringLiteral("notification"), QStringLiteral("list"),
                                ownerRepo, QStringLiteral("--json")});
}

void AgCliBridge::listAllNotifications()
{
    // Aggregation over own + starred + watching repositories. Bumping the
    // generation invalidates any stale completions still in flight.
    ++m_notifAgg.generation;
    m_notifAgg.active = true;
    m_notifAgg.repoNames.clear();
    m_notifAgg.listsDone = 0;
    m_notifAgg.fanoutPending = 0;
    m_notifAgg.accumulator.clear();

    const auto makeListJob = [this](Op op, QStringList args) {
        Job job;
        job.op = op;
        job.args = std::move(args);
        job.aggGen = m_notifAgg.generation;
        return job;
    };
    m_pending.enqueue(makeListJob(Op::Repos, {QStringLiteral("repo"), QStringLiteral("list"),
                                              QStringLiteral("--limit"), QString::number(kDefaultLimit),
                                              QStringLiteral("--json")}));
    m_pending.enqueue(makeListJob(Op::Starred, {QStringLiteral("user"), QStringLiteral("starred"),
                                                QStringLiteral("--limit"), QString::number(kDefaultLimit),
                                                QStringLiteral("--json")}));
    m_pending.enqueue(makeListJob(Op::Watching, {QStringLiteral("user"), QStringLiteral("watching"),
                                                 QStringLiteral("--limit"), QString::number(kDefaultLimit),
                                                 QStringLiteral("--json")}));
    startNext();
}

void AgCliBridge::aggregateCollectList(const QJsonDocument &doc, int aggGen)
{
    if (!m_notifAgg.active || aggGen != m_notifAgg.generation)
        return;
    if (doc.isArray()) {
        const QJsonArray items = doc.array();
        for (const QJsonValue &value : items) {
            const QString fullName = value.toObject().value(QStringLiteral("fullName")).toString();
            if (!fullName.isEmpty())
                m_notifAgg.repoNames.insert(fullName);
        }
    }
    ++m_notifAgg.listsDone;
    if (m_notifAgg.listsDone == 3)
        aggregateStartFanout();
}

void AgCliBridge::aggregateStartFanout()
{
    QStringList names = m_notifAgg.repoNames.values();
    if (names.size() > kMaxAggregateRepos)
        names = names.mid(0, kMaxAggregateRepos);
    m_notifAgg.fanoutPending = names.size();
    if (names.isEmpty()) {
        m_notifAgg.active = false;
        emit notificationsReady(QVariantList());
        return;
    }
    for (const QString &name : names) {
        Job job;
        job.op = Op::Notifications;
        job.args = QStringList{QStringLiteral("notification"), QStringLiteral("list"),
                               name, QStringLiteral("--json")};
        job.repo = name;
        job.aggregate = true;
        job.aggGen = m_notifAgg.generation;
        m_pending.enqueue(job);
    }
    startNext();
}

void AgCliBridge::aggregateCollectNotifications(const QJsonDocument &doc, const QString &repo, int aggGen)
{
    if (!m_notifAgg.active || aggGen != m_notifAgg.generation)
        return;
    if (doc.isArray()) {
        const QVariantList items = doc.array().toVariantList();
        for (const QVariant &value : items) {
            QVariantMap item = value.toMap();
            item.insert(QStringLiteral("repo"), repo);
            m_notifAgg.accumulator.append(item);
        }
    }
    if (--m_notifAgg.fanoutPending > 0)
        return;
    std::sort(m_notifAgg.accumulator.begin(), m_notifAgg.accumulator.end(),
              [](const QVariant &a, const QVariant &b) {
                  return a.toMap().value(QStringLiteral("updatedAt")).toString()
                         > b.toMap().value(QStringLiteral("updatedAt")).toString();
              });
    const QVariantList result = m_notifAgg.accumulator;
    m_notifAgg.active = false;
    m_notifAgg.accumulator.clear();
    m_notifAgg.repoNames.clear();
    emit notificationsReady(result);
}

void AgCliBridge::listRepoContents(const QString &repo, const QString &path, const QString &ref)
{
    const QString dir = path.isEmpty() ? QStringLiteral(".") : path;
    Job job;
    job.op = Op::RepoContents;
    job.args = QStringList{QStringLiteral("repo"), QStringLiteral("content"), QStringLiteral("list"),
                           repo, dir, QStringLiteral("--json")};
    if (!ref.isEmpty())
        job.args << QStringLiteral("--ref") << ref;
    job.context = dir;
    job.repo = repo;
    m_pending.enqueue(job);
    startNext();
}

void AgCliBridge::readRepoFile(const QString &repo, const QString &path, const QString &ref)
{
    Job job;
    job.op = Op::RepoFile;
    job.args = QStringList{QStringLiteral("repo"), QStringLiteral("content"), QStringLiteral("view"),
                           repo, path, QStringLiteral("--json")};
    if (!ref.isEmpty())
        job.args << QStringLiteral("--ref") << ref;
    job.context = path;
    job.repo = repo;
    m_pending.enqueue(job);
    startNext();
}

void AgCliBridge::capImageWidth(QVariant docVar, qreal maxWidth, QUrl matchUrl, qreal naturalWidth)
{
    QQuickTextDocument *quickDoc = docVar.value<QQuickTextDocument *>();
    QTextDocument *doc = quickDoc ? quickDoc->textDocument() : nullptr;
    if (!doc || maxWidth <= 0)
        return;

    std::function<void(QTextFrame *)> walk = [&](QTextFrame *frame) {
        for (QTextFrame::iterator it = frame->begin(); it != frame->end(); ++it) {
            if (it.currentFrame()) {
                walk(it.currentFrame());
                continue;
            }
            const QTextBlock block = it.currentBlock();
            if (!block.isValid())
                continue;
            for (QTextBlock::iterator bit = block.begin(); !bit.atEnd(); ++bit) {
                const QTextFragment frag = bit.fragment();
                if (!frag.isValid() || !frag.charFormat().isImageFormat())
                    continue;
                QTextImageFormat fmt = frag.charFormat().toImageFormat();
                if (!matchUrl.isEmpty()) {
                    // Probe-driven: cap one image whose natural size is known.
                    // The format stores the name as written in the markdown;
                    // resolve it the same way the image handler does.
                    QUrl url(fmt.name());
                    if (url.isRelative() && !doc->baseUrl().isEmpty())
                        url = doc->baseUrl().resolved(url);
                    if (url != matchUrl)
                        continue;
                    if (naturalWidth <= maxWidth || fmt.width() == maxWidth)
                        continue;
                } else {
                    // Resize pass: re-cap images already carrying an explicit
                    // width larger than the available space.
                    if (fmt.width() <= 0 || fmt.width() <= maxWidth)
                        continue;
                }
                QTextCursor cursor(doc);
                cursor.setPosition(frag.position());
                cursor.setPosition(frag.position() + frag.length(), QTextCursor::KeepAnchor);
                fmt.setWidth(maxWidth);
                cursor.mergeCharFormat(fmt);
            }
        }
    };
    walk(doc->rootFrame());
}

void AgCliBridge::cloneRepo(const QString &repo, const QString &directory)
{
    const QString trimmed = repo.trimmed();
    QString argument = trimmed;
    // The owner/repo shorthand is expanded by ag-cli to an https URL. For the
    // SSH transfer mode the explicit scp-style remote is passed instead;
    // fully qualified URLs are left alone.
    if (NetEnv::gitProtocol() == QLatin1String("ssh") && trimmed.contains(QLatin1Char('/'))
        && !trimmed.contains(QStringLiteral("://")) && !trimmed.startsWith(QLatin1String("git@"))) {
        argument = QStringLiteral("git@atomgit.com:") + trimmed + QStringLiteral(".git");
    }
    QStringList args{QStringLiteral("repo"), QStringLiteral("clone"), argument};
    if (!directory.isEmpty())
        args << directory;
    // The clone argument may be an SSH URL, so the repository identity is kept
    // separately: it is the key the local path is remembered under.
    enqueue(Op::Clone, args, trimmed);
}

void AgCliBridge::browse(const QString &url)
{
    QDesktopServices::openUrl(QUrl::fromUserInput(url));
}

void AgCliBridge::copyToClipboard(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
}

QString AgCliBridge::defaultCloneDir(const QString &repoFullName) const
{
    const QString name = repoFullName.section(QLatin1Char('/'), -1);
    // The clone directory is a user preference; ~/git stays the fallback.
    QString base = QSettings().value(QStringLiteral("clone/baseDirectory")).toString().trimmed();
    if (base.isEmpty())
        base = QStandardPaths::writableLocation(QStandardPaths::HomeLocation)
               + QStringLiteral("/git");
    return QDir(base).filePath(name);
}

QString AgCliBridge::localPathFor(const QString &repoFullName) const
{
    return QSettings().value(QStringLiteral("localRepos/") + repoFullName).toString();
}

void AgCliBridge::rememberLocalPath(const QString &repoFullName, const QString &path)
{
    QSettings().setValue(QStringLiteral("localRepos/") + repoFullName, path);
}

void AgCliBridge::enqueue(Op op, const QStringList &args)
{
    enqueue(op, args, QString());
}

void AgCliBridge::enqueue(Op op, const QStringList &args, const QString &context)
{
    m_pending.enqueue({op, args, QString(), context});
    startNext();
}

void AgCliBridge::startNext()
{
    while (m_active < kMaxConcurrent && !m_pending.isEmpty()) {
        const Job job = m_pending.dequeue();
        QProcess *proc = new QProcess(this);
        proc->setProperty("op", static_cast<int>(job.op));
        proc->setProperty("context", job.context);
        proc->setProperty("repo", job.repo);
        proc->setProperty("aggregate", job.aggregate);
        proc->setProperty("aggGen", job.aggGen);
        m_running.append(proc);
        ++m_active;
        emit busyChanged();

        if (job.op == Op::Clone || job.op == Op::Login) {
            const bool isLogin = (job.op == Op::Login);
            connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc, isLogin]() {
                QString text = QString::fromUtf8(proc->readAllStandardOutput());
                text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
                if (isLogin)
                    emit loginProgress(text);
                else
                    emit cloneProgress(text);
            });
            connect(proc, &QProcess::readyReadStandardError, this, [this, proc, isLogin]() {
                QString text = QString::fromUtf8(proc->readAllStandardError());
                text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
                if (isLogin)
                    emit loginProgress(text);
                else
                    emit cloneProgress(text);
            });
        }

        connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
                [this, proc](int exitCode, QProcess::ExitStatus) {
                    onJobFinished(proc, exitCode);
                });

        // Proxy settings apply to every invocation: ag-cli re-reads them from
        // its environment, so a change takes effect on the next command.
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        NetEnv::applyProxy(env);
        proc->setProcessEnvironment(env);

        proc->start(m_customPath.isEmpty() ? QStringLiteral("ag-cli") : m_customPath, job.args);
        if (!job.stdinData.isEmpty()) {
            proc->write(job.stdinData.toUtf8());
            proc->write("\n");
            proc->closeWriteChannel();
        }
    }
}

void AgCliBridge::onJobFinished(QProcess *proc, int exitCode)
{
    const Op op = static_cast<Op>(proc->property("op").toInt());
    const QByteArray out = proc->readAllStandardOutput();
    const QByteArray err = proc->readAllStandardError();
    const bool failedToStart = (proc->error() == QProcess::FailedToStart);

    m_running.removeOne(proc);
    proc->deleteLater();
    --m_active;
    emit busyChanged();

    if (failedToStart) {
        setAvailable(false);
        setAuth(false, QString());
        emit errorOccurred(opName(op), tr("ag-cli was not found. Install it and make sure it is on your PATH."));
    } else if (op == Op::Clone) {
        if (exitCode == 0) {
            const QStringList args = proc->arguments();
            // ag-cli repo clone <repo> [<dir>]
            if (args.size() >= 4) {
                const QString repoFullName = proc->property("context").toString();
                rememberLocalPath(repoFullName.isEmpty() ? args.value(2) : repoFullName,
                                  args.value(3));
            }
            emit cloneFinished(true, QString());
        } else {
            emit cloneFinished(false, stderrSummary(err, exitCode));
        }
    } else if (op == Op::Login) {
        if (exitCode == 0) {
            emit loginFinished(true, QString());
            refreshAuth();
        } else {
            emit loginFinished(false, stderrSummary(err, exitCode));
        }
    } else if (op == Op::Logout) {
        if (exitCode == 0) {
            emit logoutFinished(true, QString());
            refreshAuth();
        } else {
            emit logoutFinished(false, stderrSummary(err, exitCode));
        }
    } else if (op == Op::Detect) {
        if (exitCode == 0) {
            const QJsonDocument doc = QJsonDocument::fromJson(out);
            setAvailable(true);
            // Prefer the user-provided path; fall back to PATH lookup for display.
            QString cliPath = m_customPath;
            if (cliPath.isEmpty())
                cliPath = QStandardPaths::findExecutable(QStringLiteral("ag-cli"));
            if (!cliPath.isEmpty() && cliPath != m_cliPath) {
                m_cliPath = cliPath;
                emit cliPathChanged();
            }
            const QString version = doc.object().value(QStringLiteral("version")).toString();
            if (!version.isEmpty() && version != m_version) {
                m_version = version;
                emit versionChanged();
            }
            refreshAuth();
        } else {
            setAvailable(false);
            setAuth(false, QString());
            emit errorOccurred(opName(op), stderrSummary(err, exitCode));
        }
    } else if (op == Op::Auth) {
        const QJsonDocument doc = QJsonDocument::fromJson(out);
        if (doc.isObject()) {
            const QJsonObject obj = doc.object();
            const QJsonValue acct = obj.value(QStringLiteral("localAccount"));
            const QString account = acct.isString() ? acct.toString() : QString();
            if (account != m_account) {
                m_account = account;
                // account rides on the authOkChanged notify signal.
            }
            setAuth(obj.value(QStringLiteral("ok")).toBool(),
                    obj.value(QStringLiteral("message")).toString());
        } else {
            setAuth(false, stderrSummary(err, exitCode));
        }
    } else if (exitCode != 0) {
        const int aggGen = proc->property("aggGen").toInt();
        if (proc->property("aggregate").toBool()) {
            // Fan-out failures are tolerated: the repo just contributes nothing.
            aggregateCollectNotifications(QJsonDocument(), proc->property("repo").toString(), aggGen);
        } else {
            if (aggGen > 0 && (op == Op::Repos || op == Op::Starred || op == Op::Watching))
                aggregateCollectList(QJsonDocument(), aggGen);
            emit errorOccurred(opName(op), stderrSummary(err, exitCode));
        }
    } else {
        const QJsonDocument doc = QJsonDocument::fromJson(out);
        const int aggGen = proc->property("aggGen").toInt();
        if (proc->property("aggregate").toBool()) {
            aggregateCollectNotifications(doc, proc->property("repo").toString(), aggGen);
        } else {
            // Aggregated repo-list jobs still emit their normal Ready signals.
            if (aggGen > 0 && (op == Op::Repos || op == Op::Starred || op == Op::Watching))
                aggregateCollectList(doc, aggGen);
            dispatch(op, doc, proc->property("repo").toString(), proc->property("context").toString());
        }
    }

    startNext();
}

void AgCliBridge::dispatch(Op op, const QJsonDocument &doc, const QString &repo, const QString &context)
{
    // repo content list returns a JSON array of directory entries; the
    // requested repo and path ride along so the UI can match late responses.
    if (op == Op::RepoContents) {
        const QVariantList list = doc.isNull() ? QVariantList() : doc.array().toVariantList();
        emit contentsReady(repo, context, list);
        return;
    }
    // repo content view --json returns a single file object with Base64 content.
    if (op == Op::RepoFile) {
        if (!doc.isObject()) {
            emit errorOccurred(opName(op), tr("Unexpected response from ag-cli."));
            return;
        }
        QVariantMap file = doc.object().toVariantMap();
        if (file.value(QStringLiteral("encoding")).toString() == QStringLiteral("base64")) {
            QByteArray encoded = file.value(QStringLiteral("content")).toString().toUtf8();
            encoded.replace('\n', QByteArray());
            encoded.replace('\r', QByteArray());
            const QByteArray raw = QByteArray::fromBase64(encoded);
            file.insert(QStringLiteral("text"), QString::fromUtf8(raw));
            // Images would be corrupted by the UTF-8 decode above, so the raw
            // bytes are also cached to disk for the QML Image preview.
            const QString ext = QFileInfo(context).suffix().toLower();
            if (kImageExtensions.contains(ext)) {
                const QString localPath = cacheImagePreview(raw, ext);
                if (!localPath.isEmpty())
                    file.insert(QStringLiteral("localPath"), localPath);
            }
        }
        emit fileReady(repo, context, file);
        return;
    }
    // repo view returns a single JSON object, unlike the list operations.
    if (op == Op::ViewRepo) {
        if (!doc.isObject()) {
            emit errorOccurred(opName(op), tr("Unexpected response from ag-cli."));
            return;
        }
        emit repoReady(doc.object().toVariantMap());
        return;
    }
    if (!doc.isArray() && !doc.isNull()) {
        emit errorOccurred(opName(op), tr("Unexpected response from ag-cli."));
        return;
    }
    const QVariantList list = doc.isNull() ? QVariantList() : doc.array().toVariantList();
    switch (op) {
    case Op::Repos:
    case Op::Search:
        emit reposReady(list);
        break;
    case Op::Starred:
        emit starredReady(list);
        break;
    case Op::Watching:
        emit watchingReady(list);
        break;
    case Op::PullRequests:
        emit pullRequestsReady(list);
        break;
    case Op::Issues:
        emit issuesReady(list);
        break;
    case Op::Branches:
        emit branchesReady(list);
        break;
    case Op::Commits:
        emit commitsReady(list);
        break;
    case Op::Releases:
        emit releasesReady(list);
        break;
    case Op::Notifications:
        emit notificationsReady(list);
        break;
    default:
        break;
    }
}

QString AgCliBridge::opName(Op op) const
{
    switch (op) {
    case Op::Detect: return QStringLiteral("cli");
    case Op::Auth: return QStringLiteral("auth");
    case Op::Repos: return QStringLiteral("repos");
    case Op::Search: return QStringLiteral("repos");
    case Op::Starred: return QStringLiteral("starred");
    case Op::Watching: return QStringLiteral("watching");
    case Op::ViewRepo: return QStringLiteral("repo");
    case Op::PullRequests: return QStringLiteral("prs");
    case Op::Issues: return QStringLiteral("issues");
    case Op::Branches: return QStringLiteral("branches");
    case Op::Commits: return QStringLiteral("commits");
    case Op::Releases: return QStringLiteral("releases");
    case Op::Notifications: return QStringLiteral("notifications");
    case Op::RepoContents: return QStringLiteral("contents");
    case Op::RepoFile: return QStringLiteral("file");
    case Op::Clone: return QStringLiteral("clone");
    case Op::Login: return QStringLiteral("login");
    case Op::Logout: return QStringLiteral("logout");
    }
    return QStringLiteral("cli");
}

QString AgCliBridge::stderrSummary(const QByteArray &err, int exitCode) const
{
    const QString text = QString::fromUtf8(err).trimmed();
    if (!text.isEmpty()) {
        const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (!lines.isEmpty())
            return lines.last().trimmed();
    }
    return tr("ag-cli failed with exit code %1.").arg(exitCode);
}

void AgCliBridge::setAvailable(bool available)
{
    if (m_available == available)
        return;
    m_available = available;
    emit availableChanged();
}

void AgCliBridge::setAuth(bool ok, const QString &message)
{
    if (m_authOk == ok && m_authMessage == message)
        return;
    m_authOk = ok;
    m_authMessage = message;
    emit authOkChanged();
}
