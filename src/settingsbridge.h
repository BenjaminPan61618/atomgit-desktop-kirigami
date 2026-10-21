#ifndef SETTINGSBRIDGE_H
#define SETTINGSBRIDGE_H

#include <QObject>
#include <QPalette>
#include <QString>
#include <QVariantList>

class QProcess;
class QQmlEngine;
class QTranslator;

// Settings that are not tied to the CLI plumbing: the network proxy, the git
// transfer protocol and the UI language. The proxy values are persisted here
// and consumed by NetEnv when a child process is started; a language change
// swaps the installed translator and retranslates the running UI in place.
class SettingsBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString proxyMode READ proxyMode NOTIFY proxyChanged)
    Q_PROPERTY(QString proxyHost READ proxyHost NOTIFY proxyChanged)
    Q_PROPERTY(int proxyPort READ proxyPort NOTIFY proxyChanged)
    Q_PROPERTY(bool proxyAuthEnabled READ proxyAuthEnabled NOTIFY proxyChanged)
    Q_PROPERTY(QString proxyUser READ proxyUser NOTIFY proxyChanged)
    Q_PROPERTY(QString proxyPassword READ proxyPassword NOTIFY proxyChanged)
    Q_PROPERTY(QString noProxy READ noProxy NOTIFY proxyChanged)
    Q_PROPERTY(QString gitProtocol READ gitProtocol NOTIFY networkChanged)
    Q_PROPERTY(QString cloneDirectory READ cloneDirectory NOTIFY cloneDirectoryChanged)
    Q_PROPERTY(QString appearance READ appearance NOTIFY appearanceChanged)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(bool doctorRunning READ doctorRunning NOTIFY doctorRunningChanged)

public:
    // The translator and engine are owned by the caller (main()); this object
    // only installs/swaps the translator and asks the engine to retranslate.
    SettingsBridge(QTranslator *translator, QQmlEngine *engine, QObject *parent = nullptr);

    QString proxyMode() const;
    QString proxyHost() const;
    int proxyPort() const;
    bool proxyAuthEnabled() const;
    QString proxyUser() const;
    QString proxyPassword() const;
    QString noProxy() const;
    QString gitProtocol() const;
    // Base directory for new clones; empty means the built-in ~/git default.
    QString cloneDirectory() const;
    // "system", "light" or "dark".
    QString appearance() const;
    QString language() const;
    bool doctorRunning() const;

    // Both return an empty string on success and a translated error otherwise.
    Q_INVOKABLE QString saveProxy(const QString &mode, const QString &host, int port,
                                  bool useAuth, const QString &user, const QString &password,
                                  const QString &noProxy);
    Q_INVOKABLE QString saveNetwork(const QString &gitProtocol);
    // Empty path restores the ~/git default; "~" is expanded before saving.
    Q_INVOKABLE QString saveCloneDirectory(const QString &path);
    Q_INVOKABLE QString saveAppearance(const QString &code);
    // "system", "zh_CN" or "en"; applied and persisted immediately.
    Q_INVOKABLE void setLanguage(const QString &code);
    // Read-only network probe (ag-cli doctor --live --json).
    Q_INVOKABLE void runDoctor();

Q_SIGNALS:
    void proxyChanged();
    void networkChanged();
    void cloneDirectoryChanged();
    void appearanceChanged();
    void languageChanged();
    void doctorRunningChanged();
    void doctorFinished(bool ok, const QVariantList &checks);

private:
    void applyLanguage(const QString &code);
    void applyAppearance(const QString &code);
    void finishDoctor(bool ok, const QVariantList &checks);

    QTranslator *m_translator = nullptr;
    QQmlEngine *m_engine = nullptr;
    QProcess *m_doctor = nullptr;
    bool m_doctorRunning = false;
};

#endif // SETTINGSBRIDGE_H
