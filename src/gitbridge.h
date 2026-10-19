#ifndef GITBRIDGE_H
#define GITBRIDGE_H

#include <QObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQueue>
#include <QVariantList>

// GitBridge runs read-only and mutating operations of a local git repository
// on behalf of QML. Operations are executed serially through one QProcess.
class GitBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString repoPath READ repoPath NOTIFY repoPathChanged)
    Q_PROPERTY(QString branch READ branch NOTIFY statusMetaChanged)
    Q_PROPERTY(int ahead READ ahead NOTIFY statusMetaChanged)
    Q_PROPERTY(int behind READ behind NOTIFY statusMetaChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString gitVersion READ gitVersion NOTIFY gitVersionChanged)

public:
    explicit GitBridge(QObject *parent = nullptr);

    QString repoPath() const { return m_repoPath; }
    QString branch() const { return m_branch; }
    int ahead() const { return m_ahead; }
    int behind() const { return m_behind; }
    bool busy() const { return m_busy; }
    QString gitVersion() const { return m_gitVersion; }

    Q_INVOKABLE void openRepo(const QString &path);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void loadDiff(const QString &path, bool staged, bool untracked);
    Q_INVOKABLE void commit(const QString &message, const QVariantList &files);
    Q_INVOKABLE void pull();
    Q_INVOKABLE void push();
    // Retries after the interactive credential / GPG dialogs.
    Q_INVOKABLE void pushWithCredentials(const QString &username, const QString &password);
    Q_INVOKABLE void pullWithCredentials(const QString &username, const QString &password);
    Q_INVOKABLE void commitWithGpgPassphrase(const QString &passphrase);

signals:
    void repoPathChanged();
    void statusMetaChanged();
    void busyChanged();
    void gitVersionChanged();
    void statusReady(const QVariantList &files);
    void diffReady(const QString &path, const QString &text);
    void opFinished(const QString &op, bool ok, const QString &message);
    // Emitted instead of opFinished(fail) when git asked for interactive
    // input we cannot provide from QProcess; the UI shows a dialog.
    // isRetry is true when the failed job already carried credentials, so
    // the dialog can show "authentication failed, try again".
    void credentialsNeeded(const QString &op, bool isRetry);   // "push" / "pull"
    void gpgPassphraseNeeded(const QString &op, bool isRetry); // "commit"

private:
    enum class Kind { Status, Diff, Add, Commit, Pull, Push };

    struct Job {
        Kind kind;
        QStringList args;
        QString filePath; // diff target
        QStringList configs;            // extra "-c key=value" pairs
        QProcessEnvironment extraEnv;   // env overrides for this job only
    };

    void enqueue(const Job &job);
    void startNext();
    void onFinished(int exitCode, QProcess::ExitStatus status);
    void setBusy(bool busy);
    void parseStatus(const QString &out);
    QString tailMessage(const QString &text) const;
    QString friendlyError(const QString &err) const;
    QString errorMessage(const QString &err) const;
    QStringList pushArgs() const;
    bool isAuthError(const QString &err) const;
    bool isGpgError(const QString &err) const;
    QString ensureGpgWrapper();

    QString m_repoPath;
    QString m_branch;
    int m_ahead = -1;
    int m_behind = -1;
    bool m_busy = false;
    QString m_gitVersion;

    QQueue<Job> m_queue;
    QProcess *m_proc = nullptr;
    Job m_current{Kind::Status, {}, {}};
    QString m_pendingCommitMessage;
    QStringList m_pendingCommitFiles;
};

#endif // GITBRIDGE_H
