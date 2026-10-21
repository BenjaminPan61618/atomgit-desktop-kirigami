import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import org.kde.kirigami 2.15 as Kirigami

Kirigami.ApplicationWindow {
    id: root

    title: "AtomGit Desktop"

    width: 1024
    height: 700
    minimumWidth: 600
    minimumHeight: 400

    property bool setupShown: false
    // Most recently opened repository (owner/repo); used by pages that need
    // repo context even when opened from the global drawer, e.g. notifications.
    property string lastRepoFullName: ""

    globalDrawer: Kirigami.GlobalDrawer {
        title: "AtomGit Desktop"
        titleIcon: "qrc:/icons/ag-desktop-kirigami.png"
        actions: [
            Kirigami.Action {
                text: qsTr("Repositories")
                icon.name: "applications-development"
                onTriggered: {
                    pageStack.clear()
                    pageStack.push(Qt.resolvedUrl("ReposPage.qml"))
                }
            },
            Kirigami.Action {
                text: qsTr("Notifications")
                icon.name: "notifications"
                onTriggered: {
                    pageStack.clear()
                    pageStack.push(Qt.resolvedUrl("NotificationsPage.qml"))
                }
            },
            Kirigami.Action {
                text: qsTr("Settings")
                icon.name: "settings-configure"
                onTriggered: {
                    pageStack.clear()
                    pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
                }
            },
            Kirigami.Action {
                text: qsTr("About")
                icon.name: "help-about"
                onTriggered: {
                    pageStack.clear()
                    pageStack.push(Qt.resolvedUrl("AboutPage.qml"))
                }
            }
        ]
    }

    pageStack.initialPage: Qt.resolvedUrl("ReposPage.qml")
    // One page at a time: with the default side-by-side mode (wideMode)
    // the PageRow gives pushed pages a larger width than the visible
    // column, clipping the diff view off-screen. wideMode itself is
    // read-only (width >= defaultColumnWidth*2), so pin the threshold
    // impossibly high to force SingleColumn mode.
    pageStack.defaultColumnWidth: 100000

    function evaluateState() {
        if (!agCli.available)
            showSetup("missing")
        else if (!agCli.authOk)
            showSetup("auth")
    }

    function showSetup(mode) {
        if (setupShown)
            return
        setupShown = true
        pageStack.clear()
        pageStack.push(Qt.resolvedUrl("SetupPage.qml"), { "mode": mode })
    }

    function leaveSetup() {
        setupShown = false
        pageStack.clear()
        pageStack.push(Qt.resolvedUrl("ReposPage.qml"))
    }

    Connections {
        target: agCli
        function onAvailableChanged() { root.evaluateState() }
        function onAuthOkChanged() { root.evaluateState() }
        function onErrorOccurred(op, message) {
            showPassiveNotification(message, "long")
        }
    }

    Component.onCompleted: {
        evaluateState()
    }
}
