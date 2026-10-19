import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.Page {
    id: page

    // "missing": ag-cli binary not found; "auth": not logged in
    property string mode: "missing"
    property bool loggingIn: false
    property string loginLog: ""
    property string authUrl: ""
    property string loginError: ""
    property bool loginCancelled: false

    function startBrowserLogin() {
        page.loggingIn = true
        page.loginLog = ""
        page.authUrl = ""
        page.loginError = ""
        agCli.login()
    }

    function startTokenLogin() {
        page.loggingIn = true
        page.loginLog = ""
        page.authUrl = ""
        page.loginError = ""
        agCli.loginWithToken(tokenField.text)
    }

    title: qsTr("Setup")
    padding: Kirigami.Units.gridUnit

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 30)
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            Layout.alignment: Qt.AlignHCenter
            source: page.mode === "missing" ? "dialog-warning" : "lock-dialog"
            Layout.preferredWidth: Kirigami.Units.iconSizes.huge
            Layout.preferredHeight: Kirigami.Units.iconSizes.huge
        }

        Kirigami.Heading {
            Layout.alignment: Qt.AlignHCenter
            text: page.mode === "missing" ? qsTr("ag-cli not found") : qsTr("Not logged in")
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            visible: page.mode === "missing"
            text: qsTr("AtomGit Desktop needs the ag-cli command line tool. Install it, make sure it is on your PATH, then click Recheck.")
        }

        // ---- Auth mode: integrated login ----

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            visible: page.mode === "auth"
            text: qsTr("Log in to AtomGit to continue. The browser authorization flow opens atomgit.com; you can also paste a personal access token below.")
        }

        QQC2.Button {
            Layout.alignment: Qt.AlignHCenter
            visible: page.mode === "auth"
            enabled: !page.loggingIn
            icon.name: "internet-web-browser"
            text: page.loggingIn ? qsTr("Waiting for authorization…") : qsTr("Log in via Browser")
            onClicked: page.startBrowserLogin()
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            visible: page.mode === "auth" && page.loggingIn
            spacing: Kirigami.Units.smallSpacing

            QQC2.BusyIndicator {
                running: page.loggingIn
                Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                Layout.preferredHeight: Kirigami.Units.iconSizes.medium
            }
            QQC2.Label {
                visible: page.authUrl.length > 0
                text: "<a href=\"" + page.authUrl + "\">" + qsTr("Browser didn't open? Open the authorization page") + "</a>"
                textFormat: Text.RichText
                onLinkActivated: agCli.browse(page.authUrl)
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.NoButton
                }
            }
        }

        QQC2.Button {
            Layout.alignment: Qt.AlignHCenter
            visible: page.mode === "auth" && page.loggingIn
            text: qsTr("Cancel")
            onClicked: {
                page.loginCancelled = true
                agCli.cancelLogin()
                page.loggingIn = false
            }
        }

        QQC2.ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Kirigami.Units.gridUnit * 5
            visible: page.mode === "auth" && page.loginLog.length > 0

            QQC2.TextArea {
                readOnly: true
                text: page.loginLog
                wrapMode: Text.Wrap
                font.family: "monospace"
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                opacity: 0.8
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: page.mode === "auth" && page.loginError.length > 0
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            color: Kirigami.Theme.negativeTextColor
            text: page.loginError
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: page.mode === "auth"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            text: qsTr("Or paste a personal access token:")
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.mode === "auth"
            spacing: Kirigami.Units.smallSpacing

            QQC2.TextField {
                id: tokenField
                Layout.fillWidth: true
                enabled: !page.loggingIn
                echoMode: TextInput.Password
                placeholderText: qsTr("Personal access token")
                onAccepted: {
                    if (text.trim().length > 0)
                        page.startTokenLogin()
                }
            }
            QQC2.Button {
                text: qsTr("Log in with Token")
                icon.name: "dialog-password"
                enabled: !page.loggingIn && tokenField.text.trim().length > 0
                onClicked: page.startTokenLogin()
            }
        }

        // ---- Missing mode: manual CLI path ----

        QQC2.Label {
            Layout.fillWidth: true
            visible: page.mode === "missing"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            text: qsTr("Or specify the ag-cli executable manually:")
        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.mode === "missing"
            spacing: Kirigami.Units.smallSpacing

            QQC2.TextField {
                id: cliPathField
                Layout.fillWidth: true
                placeholderText: qsTr("Full path to ag-cli, e.g. /usr/local/bin/ag-cli")
                onAccepted: usePathButton.clicked()
            }
            QQC2.Button {
                icon.name: "document-open"
                text: qsTr("Browse...")
                onClicked: {
                    var picked = agCli.pickCliExecutable()
                    if (picked.length > 0)
                        cliPathField.text = picked
                }
            }
            QQC2.Button {
                id: usePathButton
                text: qsTr("Use This Path")
                icon.name: "dialog-ok-apply"
                onClicked: agCli.setCustomCliPath(cliPathField.text)
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: page.mode === "auth" && agCli.authMessage.length > 0
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            text: agCli.authMessage
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                visible: page.mode === "missing"
                icon.name: "download"
                text: qsTr("Download ag-cli")
                onClicked: agCli.browse("https://atomgit.com/hust-open-atom-club/atomgit-cli")
            }

            QQC2.Button {
                text: qsTr("Recheck")
                icon.name: "view-refresh"
                onClicked: agCli.recheck()
            }
        }
    }

    Connections {
        target: agCli
        function onAvailableChanged() {
            if (agCli.available && agCli.authOk)
                applicationWindow().leaveSetup()
            else if (agCli.available)
                page.mode = "auth"
        }
        function onAuthOkChanged() {
            if (agCli.available && agCli.authOk)
                applicationWindow().leaveSetup()
        }
        function onLoginProgress(text) {
            page.loginLog += text
            var m = text.match(/https:\/\/atomgit\.com\/oauth\/authorize\?[^\s]+/)
            if (m)
                page.authUrl = m[0]
        }
        function onLoginFinished(ok, message) {
            page.loggingIn = false
            tokenField.text = ""
            if (!ok && !page.loginCancelled)
                page.loginError = message
            page.loginCancelled = false
        }
    }
}
