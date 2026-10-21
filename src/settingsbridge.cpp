#include "settingsbridge.h"

#include "netenv.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QQmlEngine>
#include <QSettings>
#include <QStandardPaths>
#include <QTranslator>

namespace {

QString setting(const QString &key, const QString &fallback = QString())
{
    return QSettings().value(key, fallback).toString();
}

QVariantMap checkEntry(const QString &id, const QString &status, const QString &message,
                       const QString &hint)
{
    return {{QStringLiteral("id"), id},
            {QStringLiteral("status"), status},
            {QStringLiteral("message"), message},
            {QStringLiteral("hint"), hint}};
}

// Copies a bundled color scheme to the data dir and returns its path, so
// plasma-integration can open it like any other installed .colors file.
QString ensureSchemeFile(const QString &name)
{
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                            + QStringLiteral("/color-schemes");
    QDir().mkpath(dirPath);
    const QString path = dirPath + QLatin1Char('/') + name;

    QFile resource(QStringLiteral(":/resources/") + name);
    if (!resource.open(QIODevice::ReadOnly))
        return QString();
    const QByteArray contents = resource.readAll();

    QFile target(path);
    if (target.open(QIODevice::ReadOnly)) {
        const bool upToDate = (target.readAll() == contents);
        target.close();
        if (upToDate)
            return path;
    }
    if (target.open(QIODevice::WriteOnly | QIODevice::Truncate))
        target.write(contents);
    return path;
}

// Breeze color scheme values, so the forced appearance matches what the
// Kirigami/QQC2 widgets expect on a KDE desktop.
QPalette breezePalette(bool dark)
{
    const QColor window = dark ? QColor(42, 46, 50) : QColor(239, 240, 241);
    const QColor view = dark ? QColor(27, 30, 32) : QColor(252, 252, 252);
    const QColor button = dark ? QColor(49, 54, 59) : QColor(239, 240, 241);
    const QColor text = dark ? QColor(252, 252, 252) : QColor(35, 38, 41);
    const QColor disabled = dark ? QColor(161, 169, 177) : QColor(162, 168, 175);
    const QColor highlight = QColor(61, 174, 233);
    const QColor highlightedText = QColor(252, 252, 252);

    QPalette palette;
    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, view);
    palette.setColor(QPalette::AlternateBase, dark ? QColor(35, 38, 41) : QColor(246, 246, 246));
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, QColor(255, 255, 255));
    palette.setColor(QPalette::Highlight, highlight);
    palette.setColor(QPalette::HighlightedText, highlightedText);
    palette.setColor(QPalette::ToolTipBase, button);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Link, dark ? QColor(29, 153, 243) : QColor(41, 128, 185));
    palette.setColor(QPalette::LinkVisited, QColor(155, 89, 182));
    palette.setColor(QPalette::PlaceholderText, disabled);
    palette.setColor(QPalette::Disabled, QPalette::Text, disabled);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    return palette;
}

} // namespace

SettingsBridge::SettingsBridge(QTranslator *translator, QQmlEngine *engine, QObject *parent)
    : QObject(parent)
    , m_translator(translator)
    , m_engine(engine)
{
    // Restore the saved appearance and language before the first QML load.
    applyAppearance(appearance());
    applyLanguage(language());
}

QString SettingsBridge::proxyMode() const { return NetEnv::proxyMode(); }

QString SettingsBridge::proxyHost() const
{
    return setting(QStringLiteral("net/proxyHost"));
}

int SettingsBridge::proxyPort() const
{
    return QSettings().value(QStringLiteral("net/proxyPort")).toInt();
}

bool SettingsBridge::proxyAuthEnabled() const
{
    return QSettings().value(QStringLiteral("net/proxyAuth")).toBool();
}

QString SettingsBridge::proxyUser() const
{
    return setting(QStringLiteral("net/proxyUser"));
}

QString SettingsBridge::proxyPassword() const
{
    return setting(QStringLiteral("net/proxyPassword"));
}

QString SettingsBridge::noProxy() const
{
    return setting(QStringLiteral("net/noProxy"));
}

QString SettingsBridge::gitProtocol() const { return NetEnv::gitProtocol(); }

QString SettingsBridge::cloneDirectory() const
{
    return setting(QStringLiteral("clone/baseDirectory"));
}

QString SettingsBridge::appearance() const
{
    const QString code = setting(QStringLiteral("ui/appearance"));
    return (code == QLatin1String("light") || code == QLatin1String("dark"))
               ? code
               : QStringLiteral("system");
}

QString SettingsBridge::language() const
{
    const QString code = setting(QStringLiteral("ui/language"));
    return (code == QLatin1String("zh_CN") || code == QLatin1String("en")) ? code
                                                                          : QStringLiteral("system");
}

bool SettingsBridge::doctorRunning() const { return m_doctorRunning; }

QString SettingsBridge::saveProxy(const QString &mode, const QString &host, int port,
                                  bool useAuth, const QString &user, const QString &password,
                                  const QString &noProxy)
{
    if (mode != QLatin1String("system") && mode != QLatin1String("none")
        && mode != QLatin1String("manual"))
        return tr("Unknown proxy mode.");
    if (mode == QLatin1String("manual")) {
        if (host.trimmed().isEmpty())
            return tr("Enter a proxy host name or address.");
        if (port <= 0 || port > 65535)
            return tr("The proxy port must be between 1 and 65535.");
        if (useAuth && user.trimmed().isEmpty())
            return tr("Enter the proxy user name, or turn off proxy authentication.");
    }

    QSettings s;
    s.setValue(QStringLiteral("net/proxyMode"), mode);
    s.setValue(QStringLiteral("net/proxyHost"), host.trimmed());
    s.setValue(QStringLiteral("net/proxyPort"), port);
    s.setValue(QStringLiteral("net/proxyAuth"), useAuth);
    s.setValue(QStringLiteral("net/proxyUser"), useAuth ? user.trimmed() : QString());
    s.setValue(QStringLiteral("net/proxyPassword"), useAuth ? password : QString());
    s.setValue(QStringLiteral("net/noProxy"), noProxy.trimmed());
    emit proxyChanged();
    return QString();
}

QString SettingsBridge::saveNetwork(const QString &gitProtocol)
{
    if (gitProtocol != QLatin1String("https") && gitProtocol != QLatin1String("ssh"))
        return tr("Unknown transfer protocol.");

    QSettings().setValue(QStringLiteral("net/gitProtocol"), gitProtocol);
    emit networkChanged();
    return QString();
}

QString SettingsBridge::saveCloneDirectory(const QString &path)
{
    QString expanded = path.trimmed();
    if (!expanded.isEmpty()) {
        if (expanded == QLatin1String("~"))
            expanded = QDir::homePath();
        else if (expanded.startsWith(QLatin1String("~/")))
            expanded = QDir::homePath() + expanded.mid(1);
        if (!QDir::isAbsolutePath(expanded))
            return tr("Enter an absolute directory path.");

        QDir dir(expanded);
        if (!dir.exists() && !dir.mkpath(QStringLiteral(".")))
            return tr("The directory could not be created.");
        if (!QFileInfo(expanded).isWritable())
            return tr("The directory is not writable.");
    }

    QSettings().setValue(QStringLiteral("clone/baseDirectory"), expanded);
    emit cloneDirectoryChanged();
    return QString();
}

QString SettingsBridge::saveAppearance(const QString &code)
{
    if (code != QLatin1String("system") && code != QLatin1String("light")
        && code != QLatin1String("dark"))
        return tr("Unknown appearance.");

    QSettings().setValue(QStringLiteral("ui/appearance"), code);
    applyAppearance(code);
    emit appearanceChanged();
    return QString();
}

void SettingsBridge::applyAppearance(const QString &code)
{
    if (!qApp)
        return;

    // Same protocol KColorSchemeManager uses: plasma-integration reads the
    // KDE_COLOR_SCHEME_PATH application property when the application palette
    // changes, loads that scheme and pushes it to the QML platform theme.
    // The property must be set before the palette change.
    QString schemePath;
    if (code == QLatin1String("dark"))
        schemePath = ensureSchemeFile(QStringLiteral("BreezeDark.colors"));
    else if (code == QLatin1String("light"))
        schemePath = ensureSchemeFile(QStringLiteral("BreezeLight.colors"));
    qApp->setProperty("KDE_COLOR_SCHEME_PATH", schemePath);

    if (code == QLatin1String("dark"))
        qApp->setPalette(breezePalette(true));
    else if (code == QLatin1String("light"))
        qApp->setPalette(breezePalette(false));
    else
        // A default-constructed palette hands control back to the platform
        // theme, so the app follows the desktop colors again.
        qApp->setPalette(QPalette());
}

void SettingsBridge::setLanguage(const QString &code)
{
    const QString normalized = (code == QLatin1String("zh_CN") || code == QLatin1String("en"))
                                   ? code
                                   : QStringLiteral("system");
    QSettings().setValue(QStringLiteral("ui/language"), normalized);
    applyLanguage(normalized);
    emit languageChanged();
}

void SettingsBridge::applyLanguage(const QString &code)
{
    if (!m_translator)
        return;

    QCoreApplication::removeTranslator(m_translator);

    // English is the source language of the sources: no .qm is needed.
    QString name = (code == QLatin1String("system")) ? QLocale::system().name() : code;
    bool loaded = false;
    if (name != QLatin1String("en")) {
        loaded = m_translator->load(QStringLiteral(":/i18n/atomgit-desktop_") + name
                                    + QStringLiteral(".qm"));
        if (!loaded && name.contains(QLatin1Char('_'))) {
            loaded = m_translator->load(QStringLiteral(":/i18n/atomgit-desktop_")
                                        + name.section(QLatin1Char('_'), 0, 0)
                                        + QStringLiteral(".qm"));
        }
    }
    if (loaded)
        QCoreApplication::installTranslator(m_translator);

    if (m_engine)
        m_engine->retranslate();
}

void SettingsBridge::runDoctor()
{
    if (m_doctorRunning)
        return;

    QString cliPath = setting(QStringLiteral("cli/customPath")).trimmed();
    if (cliPath.isEmpty())
        cliPath = QStandardPaths::findExecutable(QStringLiteral("ag-cli"));
    if (cliPath.isEmpty()) {
        finishDoctor(false,
                     {checkEntry(QStringLiteral("cli"), QStringLiteral("fail"),
                                 tr("ag-cli was not found. Install it and make sure it is on your PATH."),
                                 QString())});
        return;
    }

    m_doctor = new QProcess(this);
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    NetEnv::applyProxy(env);
    m_doctor->setProcessEnvironment(env);

    connect(m_doctor, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, cliPath](int exitCode, QProcess::ExitStatus status) {
                const QByteArray out = m_doctor->readAllStandardOutput();
                const QByteArray err = m_doctor->readAllStandardError();
                m_doctor->deleteLater();
                m_doctor = nullptr;

                QVariantList checks;
                const QJsonDocument doc = QJsonDocument::fromJson(out);
                if (doc.isObject()) {
                    const QJsonArray array =
                        doc.object().value(QStringLiteral("checks")).toArray();
                    for (const QJsonValue &value : array) {
                        const QJsonObject obj = value.toObject();
                        checks.append(checkEntry(obj.value(QStringLiteral("id")).toString(),
                                                 obj.value(QStringLiteral("status")).toString(),
                                                 obj.value(QStringLiteral("message")).toString(),
                                                 obj.value(QStringLiteral("hint")).toString()));
                    }
                }
                if (checks.isEmpty()) {
                    QString detail = QString::fromUtf8(err).trimmed();
                    if (detail.isEmpty())
                        detail = tr("The connectivity test produced no result (exit code %1).").arg(exitCode);
                    checks.append(checkEntry(QStringLiteral("doctor"), QStringLiteral("fail"),
                                             detail, QString()));
                    finishDoctor(false, checks);
                    return;
                }
                finishDoctor(status == QProcess::NormalExit && exitCode == 0,
                             checks);
            });

    connect(m_doctor, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart || !m_doctor)
            return;
        m_doctor->deleteLater();
        m_doctor = nullptr;
        finishDoctor(false,
                     {checkEntry(QStringLiteral("cli"), QStringLiteral("fail"),
                                 tr("ag-cli could not be started."), QString())});
    });

    m_doctorRunning = true;
    emit doctorRunningChanged();
    m_doctor->start(cliPath, {QStringLiteral("doctor"), QStringLiteral("--live"),
                              QStringLiteral("--json")});
}

void SettingsBridge::finishDoctor(bool ok, const QVariantList &checks)
{
    m_doctorRunning = false;
    emit doctorRunningChanged();
    emit doctorFinished(ok, checks);
}
