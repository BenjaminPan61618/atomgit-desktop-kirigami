#ifndef NETENV_H
#define NETENV_H

#include <QProcessEnvironment>
#include <QString>

// Networking preferences shared by the child processes the app spawns
// (ag-cli for the API, git for clone/push). The values live in QSettings
// under "net/" so the settings UI and both bridges read the same source.
namespace NetEnv {

// "system" (inherit the environment), "none" (ignore proxies entirely) or
// "manual" (use the host/port below).
QString proxyMode();
// Proxy URL for manual mode ("http://user:pass@host:port"); empty otherwise.
QString proxyUrl();
// Hosts that bypass the proxy (comma separated), manual mode only.
QString noProxy();

// "https" or "ssh": the remote form used for repositories cloned from now on.
QString gitProtocol();

// Push the proxy configuration into a child process environment: inject the
// variables in manual mode, strip them in "none", leave "system" untouched so
// the launcher's own proxy settings keep working.
void applyProxy(QProcessEnvironment &env);

} // namespace NetEnv

#endif // NETENV_H
