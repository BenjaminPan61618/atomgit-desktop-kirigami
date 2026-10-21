import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.ScrollablePage {
    id: page

    title: qsTr("Network Proxy")

    // Local editing state: changes are applied through the Apply button so a
    // half-typed host name never reaches the child processes.
    property string mode: settings.proxyMode
    property bool manual: mode === "manual"

    Kirigami.FormLayout {
        QQC2.RadioButton {
            Kirigami.FormData.label: qsTr("Proxy:")
            text: qsTr("Follow the system settings")
            checked: page.mode === "system"
            onToggled: if (checked) page.mode = "system"
        }

        QQC2.RadioButton {
            text: qsTr("Do not use a proxy")
            checked: page.mode === "none"
            onToggled: if (checked) page.mode = "none"
        }

        QQC2.RadioButton {
            text: qsTr("Use the proxy below")
            checked: page.mode === "manual"
            onToggled: if (checked) page.mode = "manual"
        }

        QQC2.TextField {
            id: hostField
            Kirigami.FormData.label: qsTr("Proxy host:")
            enabled: page.manual
            placeholderText: qsTr("proxy.example.com")
            text: settings.proxyHost
        }

        QQC2.TextField {
            id: portField
            Kirigami.FormData.label: qsTr("Proxy port:")
            enabled: page.manual
            placeholderText: "8080"
            inputMethodHints: Qt.ImhDigitsOnly
            validator: IntValidator { bottom: 1; top: 65535 }
            text: settings.proxyPort > 0 ? String(settings.proxyPort) : ""
        }

        QQC2.CheckBox {
            id: authCheck
            Kirigami.FormData.label: qsTr("Authentication:")
            enabled: page.manual
            text: qsTr("The proxy requires a user name and password")
            checked: settings.proxyAuthEnabled
        }

        QQC2.TextField {
            id: userField
            Kirigami.FormData.label: qsTr("User name:")
            enabled: page.manual && authCheck.checked
            text: settings.proxyUser
        }

        QQC2.TextField {
            id: passwordField
            Kirigami.FormData.label: qsTr("Password:")
            enabled: page.manual && authCheck.checked
            echoMode: TextInput.Password
            text: settings.proxyPassword
        }

        QQC2.TextField {
            id: noProxyField
            Kirigami.FormData.label: qsTr("Bypass proxy for:")
            enabled: page.manual
            placeholderText: qsTr("localhost,127.0.0.1,.internal")
            text: settings.noProxy
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 30
            wrapMode: Text.WordWrap
            opacity: 0.6
            text: qsTr("The proxy applies to the API requests made by ag-cli and to clone and push operations performed through git.")
        }

        QQC2.Button {
            text: qsTr("Apply")
            icon.name: "dialog-ok-apply"
            onClicked: {
                var error = settings.saveProxy(page.mode, hostField.text,
                                               parseInt(portField.text, 10) || 0,
                                               authCheck.checked, userField.text,
                                               passwordField.text, noProxyField.text)
                if (error.length > 0)
                    page.showPassiveNotification(error, "long")
                else
                    page.showPassiveNotification(qsTr("Proxy settings saved."))
            }
        }
    }
}
