#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSysInfo>
#include <QTranslator>
#include <QtQml/qqml.h>

#include "agclibridge.h"
#include "gitbridge.h"
#include "settingsbridge.h"
#include "syntaxhighlighter.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    qmlRegisterType<SyntaxHighlighter>("AtomGit", 1, 0, "SyntaxHighlighter");
    QApplication::setApplicationName(QStringLiteral("atomgit-desktop"));
    QApplication::setOrganizationName(QStringLiteral("AtomGit"));
    QApplication::setApplicationVersion(QStringLiteral(ATOMGIT_DESKTOP_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/ag-desktop-kirigami.png")));
    // Theme icons (edit-clone, vcs-diff, folder, ...) come from Breeze.
    // On non-KDE desktops the platform theme is something else (Adwaita,
    // ...) which lacks those names, so fall back to Breeze; the flatpak
    // package bundles it, and on KDE hosts this fallback never triggers.
    QIcon::setFallbackThemeName(QStringLiteral("breeze"));

    AgCliBridge bridge;
    GitBridge gitBridge;

    QQmlApplicationEngine engine;
    // Owns the language preference: it installs the saved translator before
    // the first QML load and swaps it in place when the user changes language.
    QTranslator translator;
    SettingsBridge settings(&translator, &engine);

    engine.rootContext()->setContextProperty(QStringLiteral("agCli"), &bridge);
    engine.rootContext()->setContextProperty(QStringLiteral("git"), &gitBridge);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("qtVersion"), QString::fromLatin1(qVersion()));
    // e.g. "Ubuntu 24.04.3 LTS (x86_64, kernel 6.8.0-71-generic)"
    const QString osInfo = QStringLiteral("%1 (%2, kernel %3)")
                               .arg(QSysInfo::prettyProductName(),
                                    QSysInfo::currentCpuArchitecture(),
                                    QSysInfo::kernelVersion());
    engine.rootContext()->setContextProperty(QStringLiteral("osInfo"), osInfo);
    engine.rootContext()->setContextProperty(QStringLiteral("appVersion"), QApplication::applicationVersion());
    engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return QApplication::exec();
}
