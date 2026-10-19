#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSysInfo>
#include <QTranslator>

#include "agclibridge.h"
#include "gitbridge.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("atomgit-desktop"));
    QApplication::setOrganizationName(QStringLiteral("AtomGit"));
    QApplication::setApplicationVersion(QStringLiteral(ATOMGIT_DESKTOP_VERSION));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/ag-desktop-kirigami.png")));

    QTranslator translator;
    const QString lang = QLocale::system().name();
    bool loaded = translator.load(QStringLiteral(":/i18n/atomgit-desktop_") + lang + QStringLiteral(".qm"));
    if (!loaded) {
        const QString shortLang = lang.section(QLatin1Char('_'), 0, 0);
        if (!shortLang.isEmpty() && shortLang != lang)
            loaded = translator.load(QStringLiteral(":/i18n/atomgit-desktop_") + shortLang + QStringLiteral(".qm"));
    }
    if (loaded)
        app.installTranslator(&translator);

    AgCliBridge bridge;
    GitBridge gitBridge;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("agCli"), &bridge);
    engine.rootContext()->setContextProperty(QStringLiteral("git"), &gitBridge);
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
