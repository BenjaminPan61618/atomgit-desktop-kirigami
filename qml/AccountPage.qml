import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami

// Simple account management: show the logged-in user and allow sign-out.
Kirigami.Page {
    id: page

    title: qsTr("Account")
    padding: Kirigami.Units.gridUnit

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 30)
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            Layout.alignment: Qt.AlignHCenter
            source: "user-identity"
            Layout.preferredWidth: Kirigami.Units.iconSizes.huge
            Layout.preferredHeight: Kirigami.Units.iconSizes.huge
        }

        Kirigami.Heading {
            Layout.alignment: Qt.AlignHCenter
            text: agCli.account.length > 0 ? agCli.account : qsTr("Unknown account")
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            visible: agCli.authMessage.length > 0
            wrapMode: Text.WordWrap
            opacity: 0.7
            text: agCli.authMessage
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Kirigami.Units.largeSpacing

            QQC2.Button {
                text: qsTr("Recheck")
                icon.name: "view-refresh"
                onClicked: agCli.refreshAuth()
            }
            QQC2.Button {
                text: qsTr("Sign Out")
                icon.name: "system-log-out"
                onClicked: logoutDialog.open()
            }
        }
    }

    QQC2.Dialog {
        id: logoutDialog
        title: qsTr("Sign Out")
        modal: true
        anchors.centerIn: parent
        standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel

        QQC2.Label {
            text: qsTr("Remove the locally stored credentials for %1? You can log in again at any time.").arg(agCli.account)
            wrapMode: Text.WordWrap
        }

        onAccepted: agCli.logout()
    }

    Connections {
        target: agCli
        function onLogoutFinished(ok, message) {
            // On success authOk flips to false and the main window returns
            // to the setup page automatically.
            if (!ok)
                showPassiveNotification(message, "long")
        }
    }
}
