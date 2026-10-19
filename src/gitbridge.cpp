#include "gitbridge.h"

#include <QProcess>
#include <QRegularExpression>

namespace {
// Cap diff output so a huge file cannot freeze the UI.
const int kMaxDiffBytes = 200 * 1024;
}

GitBridge::GitBridge(QObject *parent)
    : QObject(parent)
{
    // One-off version probe, independent of the job queue (no repo needed).
    QProcess *probe = new QProcess(this);
    probe->setProgram(QStringLiteral("git"));
    probe->setArguments({QStringLiteral("--version")});
    connect(probe, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, probe](int exitCode, QProcess::ExitStatus status) {
        if (status == QProcess::NormalExit && exitCode == 0) {
            const QStringList parts =
                QString::fromLocal8Bit(probe->readAllStandardOutput()).trimmed().split(QLatin1Char(' '));
            // "git version 2.43.0"
            if (parts.size() >= 3 && parts.at(2) != m_gitVersion) {
                m_gitVersion = parts.at(2);
                emit gitVersionChanged();
            }
        }
        probe->deleteLater();
    });
    probe->start();
}

void GitBridge::openRepo(const QString &path)
{
    if (m_repoPath == path) {
        // Re-entering the same repo (e.g. a new Changes page) still needs a
        // fresh status, or the new page would render an empty file list.
        refresh();
        return;
    }
    m_repoPath = path;
    m_branch.clear();
    m_ahead = -1;
    m_behind = -1;
    emit repoPathChanged();
    emit statusMetaChanged();
    refresh();
}

void GitBridge::enqueue(const Job &job)
{
    m_queue.enqueue(job);
    if (!m_proc)
        startNext();
}

void GitBridge::startNext()
{
    if (m_queue.isEmpty()) {
        setBusy(false);
        return;
    }
    m_current = m_queue.dequeue();
    setBusy(true);

    m_proc = new QProcess(this);
    m_proc->setProgram(QStringLiteral("git"));
    QStringList args{QStringLiteral("-c"), QStringLiteral("core.quotePath=false"),
                     QStringLiteral("-C"), m_repoPath};
    args << m_current.args;
    m_proc->setArguments(args);
    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &GitBridge::onFinished);
    m_proc->start();
}

void GitBridge::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

QString GitBridge::tailMessage(const QString &text) const
{
    const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    return lines.isEmpty() ? QString() : lines.last().trimmed();
}

// Map common git failure modes to actionable, translated messages. The raw
// git output is English and often several lines; the passive notification
// needs the category (auth / dirty worktree / rejected / network) first.
QString GitBridge::friendlyError(const QString &err) const
{
    const QString low = err.toLower();
    if (low.contains(QStringLiteral("could not read username"))
        || low.contains(QStringLiteral("could not read password"))
        || low.contains(QStringLiteral("authentication failed"))
        || low.contains(QStringLiteral("terminal prompts disabled"))
        || low.contains(QStringLiteral("permission denied (publickey"))
        || low.contains(QStringLiteral("403")) || low.contains(QStringLiteral("401")))
        return tr("Authentication failed. Run `ag-cli auth login`, then make sure git can use your credentials.");
    if (low.contains(QStringLiteral("would be overwritten by merge"))
        || low.contains(QStringLiteral("please commit or stash")))
        return tr("Pull failed: uncommitted changes would be overwritten. Commit or stash them first.");
    if (low.contains(QStringLiteral("not possible to fast-forward"))
        || low.contains(QStringLiteral("divergent branches")))
        return tr("Pull failed: local and remote branches have diverged. Push or reset your local commits first.");
    if (low.contains(QStringLiteral("failed to push some refs"))
        || low.contains(QStringLiteral("[rejected]"))
        || low.contains(QStringLiteral("fetch first")))
        return tr("Push rejected: the remote has new commits. Pull first, then push again.");
    if (low.contains(QStringLiteral("conflict")) || low.contains(QStringLiteral("automatic merge failed")))
        return tr("Merge conflict detected. Resolve the conflicted files, then commit.");
    if (low.contains(QStringLiteral("could not resolve host"))
        || low.contains(QStringLiteral("failed to connect"))
        || low.contains(QStringLiteral("connection refused"))
        || low.contains(QStringLiteral("timed out"))
        || low.contains(QStringLiteral("unable to access")))
        return tr("Network error. Check your connection and try again.");
    return QString();
}

QString GitBridge::errorMessage(const QString &err) const
{
    const QString friendly = friendlyError(err);
    if (!friendly.isEmpty())
        return friendly;
    const QString tail = tailMessage(err);
    return tail.isEmpty() ? tr("git operation failed") : tail;
}

void GitBridge::refresh()
{
    enqueue({Kind::Status,
             {QStringLiteral("status"), QStringLiteral("--porcelain=v1"), QStringLiteral("--branch")},
             {}});
}

void GitBridge::loadDiff(const QString &path, bool staged, bool untracked)
{
    QStringList args;
    if (untracked)
        args << QStringLiteral("diff") << QStringLiteral("--no-index") << QStringLiteral("--")
             << QStringLiteral("/dev/null") << path;
    else if (staged)
        args << QStringLiteral("diff") << QStringLiteral("--cached") << QStringLiteral("--") << path;
    else
        args << QStringLiteral("diff") << QStringLiteral("--") << path;
    enqueue({Kind::Diff, args, path});
}

void GitBridge::commit(const QString &message, const QVariantList &files)
{
    QStringList paths;
    for (const QVariant &v : files)
        paths << v.toString();
    if (paths.isEmpty() || message.trimmed().isEmpty())
        return;

    m_pendingCommitMessage = message;
    m_pendingCommitFiles = paths;

    QStringList addArgs{QStringLiteral("add"), QStringLiteral("--")};
    addArgs << paths;
    enqueue({Kind::Add, addArgs, {}});

    QStringList commitArgs{QStringLiteral("commit"), QStringLiteral("-m"), message, QStringLiteral("--")};
    commitArgs << paths;
    enqueue({Kind::Commit, commitArgs, {}});
}

void GitBridge::pull()
{
    enqueue({Kind::Pull, {QStringLiteral("pull"), QStringLiteral("--ff-only")}, {}});
}

void GitBridge::push()
{
    QStringList args{QStringLiteral("push")};
    // No upstream configured: publish the current branch.
    if (m_ahead >= 0 && m_behind < 0)
        args << QStringLiteral("-u") << QStringLiteral("origin") << m_branch;
    enqueue({Kind::Push, args, {}});
}

void GitBridge::onFinished(int exitCode, QProcess::ExitStatus status)
{
    const QString out = QString::fromLocal8Bit(m_proc->readAllStandardOutput());
    const QString err = QString::fromLocal8Bit(m_proc->readAllStandardError());
    const bool crashed = (status == QProcess::CrashExit);
    m_proc->deleteLater();
    m_proc = nullptr;

    switch (m_current.kind) {
    case Kind::Status:
        if (!crashed && exitCode == 0)
            parseStatus(out);
        else
            emit opFinished(QStringLiteral("status"), false,
                            tailMessage(err).isEmpty() ? tr("git status failed") : tailMessage(err));
        break;
    case Kind::Diff: {
        // git diff exits 1 when differences exist; --no-index does too.
        QString text = out.left(kMaxDiffBytes);
        if (out.size() > kMaxDiffBytes)
            text += tr("\n... (diff truncated, too large)");
        if (text.isEmpty() && !err.isEmpty())
            text = err;
        emit diffReady(m_current.filePath, text);
        break;
    }
    case Kind::Add:
        if (crashed || exitCode != 0) {
            // Drop the queued commit job: staging failed.
            for (auto it = m_queue.begin(); it != m_queue.end();) {
                if (it->kind == Kind::Commit)
                    it = m_queue.erase(it);
                else
                    ++it;
            }
            emit opFinished(QStringLiteral("commit"), false,
                            crashed ? tr("git add failed") : errorMessage(err));
        }
        break;
    case Kind::Commit: {
        const bool ok = !crashed && exitCode == 0;
        emit opFinished(QStringLiteral("commit"), ok,
                        ok ? tailMessage(out) : errorMessage(err));
        if (ok)
            refresh();
        break;
    }
    case Kind::Pull: {
        const bool ok = !crashed && exitCode == 0;
        emit opFinished(QStringLiteral("pull"), ok,
                        ok ? tailMessage(out + err) : errorMessage(err));
        refresh();
        break;
    }
    case Kind::Push: {
        const bool ok = !crashed && exitCode == 0;
        emit opFinished(QStringLiteral("push"), ok,
                        ok ? tailMessage(out + err) : errorMessage(err));
        // Refresh on failure too: e.g. a rejected push may mean the remote
        // state changed relative to what the UI shows.
        refresh();
        break;
    }
    }

    startNext();
}

void GitBridge::parseStatus(const QString &out)
{
    QVariantList files;
    const QStringList lines = out.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        if (line.startsWith(QLatin1String("## "))) {
            // "## main...origin/main [ahead 1, behind 2]" or "## main"
            QString header = line.mid(3);
            static const QRegularExpression abRe(
                QStringLiteral("\\[ahead (\\d+)(?:, behind (\\d+))?\\]|\\[behind (\\d+)\\]"));
            const QRegularExpressionMatch m = abRe.match(header);
            int ahead = 0, behind = 0;
            if (m.hasMatch()) {
                if (!m.captured(1).isEmpty())
                    ahead = m.captured(1).toInt();
                if (!m.captured(2).isEmpty())
                    behind = m.captured(2).toInt();
                if (!m.captured(3).isEmpty())
                    behind = m.captured(3).toInt();
                header = header.left(m.capturedStart()).trimmed();
            }
            const int sep = header.indexOf(QLatin1String("..."));
            m_branch = (sep >= 0 ? header.left(sep) : header).trimmed();
            // Distinguish "no upstream" (ahead/behind unknown) via header form.
            if (sep >= 0) {
                m_ahead = ahead;
                m_behind = behind;
            } else {
                m_ahead = 0;
                m_behind = -1;
            }
            emit statusMetaChanged();
            continue;
        }
        if (line.size() < 4)
            continue;
        const QString x = line.mid(0, 1);
        const QString y = line.mid(1, 1);
        QString path = line.mid(3);
        const int arrow = path.indexOf(QLatin1String(" -> "));
        if (arrow >= 0)
            path = path.mid(arrow + 4);
        if (path.startsWith(QLatin1Char('"')) && path.endsWith(QLatin1Char('"')))
            path = path.mid(1, path.size() - 2);
        const bool untracked = (x == QLatin1String("?"));
        files << QVariantMap{
            {QStringLiteral("path"), path},
            {QStringLiteral("x"), x},
            {QStringLiteral("y"), y},
            {QStringLiteral("untracked"), untracked},
            {QStringLiteral("staged"), !untracked && x != QLatin1String(" ")},
        };
    }
    emit statusReady(files);
}
