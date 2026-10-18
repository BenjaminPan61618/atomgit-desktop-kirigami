#ifndef AGCLIBRIDGE_H
#define AGCLIBRIDGE_H

#include <QObject>
#include <QQueue>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class QProcess;
class QJsonDocument;

class AgCliBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QString version READ version NOTIFY versionChanged)
    Q_PROPERTY(QString cliPath READ cliPath NOTIFY cliPathChanged)
    Q_PROPERTY(bool authOk READ authOk NOTIFY authOkChanged)
    Q_PROPERTY(QString authMessage READ authMessage NOTIFY authOkChanged)
    Q_PROPERTY(QString account READ account NOTIFY authOkChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit AgCliBridge(QObject *parent = nullptr);

    bool available() const;
    QString version() const;
    QString cliPath() const;
    bool authOk() const;
    QString authMessage() const;
    QString account() const;
    bool busy() const;

    Q_INVOKABLE void recheck();
    Q_INVOKABLE void setCustomCliPath(const QString &path);
    Q_INVOKABLE QString pickCliExecutable();
    Q_INVOKABLE void refreshAuth();
    Q_INVOKABLE void login();
    Q_INVOKABLE void loginWithToken(const QString &token);
    Q_INVOKABLE void cancelLogin();
    Q_INVOKABLE void logout();
    Q_INVOKABLE void listRepos(int limit);
    Q_INVOKABLE void searchRepos(const QString &query);
    Q_INVOKABLE void listStarred(int limit);
    Q_INVOKABLE void listWatching(int limit);
    Q_INVOKABLE void viewRepo(const QString &repo);
    Q_INVOKABLE void listPullRequests(const QString &repo, const QString &state);
    Q_INVOKABLE void listIssues(const QString &repo, const QString &state);
    Q_INVOKABLE void listBranches(const QString &repo);
    Q_INVOKABLE void listCommits(const QString &repo);
    Q_INVOKABLE void listReleases(const QString &repo);
    Q_INVOKABLE void listNotifications();
    Q_INVOKABLE void cloneRepo(const QString &repo, const QString &directory);
    Q_INVOKABLE void browse(const QString &url);
    Q_INVOKABLE QString defaultCloneDir(const QString &repoFullName) const;
    Q_INVOKABLE QString localPathFor(const QString &repoFullName) const;
    Q_INVOKABLE bool localPathExists(const QString &path) const;
    Q_INVOKABLE QString pickLocalRepoDir();
    Q_INVOKABLE void linkLocalPath(const QString &repoFullName, const QString &path);

Q_SIGNALS:
    void availableChanged();
    void versionChanged();
    void cliPathChanged();
    void authOkChanged();
    void busyChanged();

    void reposReady(const QVariantList &repos);
    void starredReady(const QVariantList &repos);
    void watchingReady(const QVariantList &repos);
    void repoReady(const QVariantMap &repo);
    void pullRequestsReady(const QVariantList &items);
    void issuesReady(const QVariantList &items);
    void branchesReady(const QVariantList &items);
    void commitsReady(const QVariantList &items);
    void releasesReady(const QVariantList &items);
    void notificationsReady(const QVariantList &items);
    void cloneProgress(const QString &text);
    void cloneFinished(bool ok, const QString &message);
    void loginProgress(const QString &text);
    void loginFinished(bool ok, const QString &message);
    void logoutFinished(bool ok, const QString &message);
    void localPathLinked(const QString &repoFullName, bool ok, const QString &message);
    void errorOccurred(const QString &op, const QString &message);

private:
    enum class Op {
        Detect,
        Auth,
        Repos,
        Search,
        Starred,
        Watching,
        ViewRepo,
        PullRequests,
        Issues,
        Branches,
        Commits,
        Releases,
        Notifications,
        Clone,
        Login,
        Logout
    };

    struct Job {
        Op op;
        QStringList args;
        QString stdinData;
    };

    void enqueue(Op op, const QStringList &args);
    void startNext();
    void onJobFinished(QProcess *proc, int exitCode);
    void dispatch(Op op, const QJsonDocument &doc);
    QString opName(Op op) const;
    QString stderrSummary(const QByteArray &err, int exitCode) const;
    void setAvailable(bool available);
    void setAuth(bool ok, const QString &message);
    void rememberLocalPath(const QString &repoFullName, const QString &path);

    bool m_available = false;
    QString m_version;
    QString m_cliPath;
    QString m_customPath; // user-provided ag-cli path, persisted; empty = use PATH lookup
    bool m_authOk = false;
    QString m_authMessage;
    QString m_account;
    int m_active = 0;
    QQueue<Job> m_pending;
    QList<QProcess *> m_running;
};

#endif // AGCLIBRIDGE_H
