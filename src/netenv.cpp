#include "netenv.h"

#include <QSettings>
#include <QUrl>
#include <qglobal.h>

namespace {

// Both ag-cli (Go's ProxyFromEnvironment) and git read proxy settings from
// the environment; upper and lower case spellings are honoured differently by
// each of them, so every name is set.
const QStringList proxyVariables()
{
    return {QStringLiteral("HTTP_PROXY"), QStringLiteral("HTTPS_PROXY"), QStringLiteral("ALL_PROXY"),
            QStringLiteral("NO_PROXY"), QStringLiteral("http_proxy"), QStringLiteral("https_proxy"),
            QStringLiteral("all_proxy"), QStringLiteral("no_proxy")};
}

// In a flatpak the sandbox environment cannot tell "no proxy configured" from
// "proxy stripped from the sandbox", so the wrapper script that delegates git
// to the host needs an explicit marker to clear the host's proxy variables.
const QString kProxyDisabledMarker = QStringLiteral("ATOMGIT_PROXY_DISABLED");

} // namespace

QString NetEnv::proxyMode()
{
    const QString mode = QSettings().value(QStringLiteral("net/proxyMode")).toString();
    if (mode == QLatin1String("none") || mode == QLatin1String("manual"))
        return mode;
    return QStringLiteral("system");
}

QString NetEnv::proxyUrl()
{
    if (proxyMode() != QLatin1String("manual"))
        return QString();

    const QString host = QSettings().value(QStringLiteral("net/proxyHost")).toString().trimmed();
    const int port = QSettings().value(QStringLiteral("net/proxyPort")).toInt();
    if (host.isEmpty() || port <= 0 || port > 65535)
        return QString();

    QString auth;
    if (QSettings().value(QStringLiteral("net/proxyAuth")).toBool()) {
        QString user = QSettings().value(QStringLiteral("net/proxyUser")).toString();
        const QString password = QSettings().value(QStringLiteral("net/proxyPassword")).toString();
        if (!user.isEmpty())
            user = QString::fromLatin1(QUrl::toPercentEncoding(user));
        const QString encodedPassword = QString::fromLatin1(QUrl::toPercentEncoding(password));
        if (!user.isEmpty() || !password.isEmpty())
            auth = user + QLatin1Char(':') + encodedPassword + QLatin1Char('@');
    }

    return QStringLiteral("http://") + auth + host + QLatin1Char(':') + QString::number(port);
}

QString NetEnv::noProxy()
{
    if (proxyMode() != QLatin1String("manual"))
        return QString();
    return QSettings().value(QStringLiteral("net/noProxy")).toString().trimmed();
}

QString NetEnv::gitProtocol()
{
    return QSettings().value(QStringLiteral("net/gitProtocol")).toString() == QLatin1String("ssh")
               ? QStringLiteral("ssh")
               : QStringLiteral("https");
}

void NetEnv::applyProxy(QProcessEnvironment &env)
{
    const QString mode = proxyMode();
    if (mode == QLatin1String("system"))
        return;

    const QString url = proxyUrl();
    const QString exempt = noProxy();
    const bool manual = (mode == QLatin1String("manual")) && !url.isEmpty();

    const QStringList keys = proxyVariables();
    for (const QString &key : qAsConst(keys)) {
        if (!manual) {
            env.remove(key);
            continue;
        }
        if (key.compare(QLatin1String("NO_PROXY"), Qt::CaseInsensitive) == 0) {
            if (exempt.isEmpty())
                env.remove(key);
            else
                env.insert(key, exempt);
        } else {
            env.insert(key, url);
        }
    }

    if (manual)
        env.remove(kProxyDisabledMarker);
    else
        env.insert(kProxyDisabledMarker, QStringLiteral("1"));
}
