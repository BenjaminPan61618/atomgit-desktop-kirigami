import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

// Settings hub: account state plus entry points to the network proxy, the
// network behaviour and the language sub-pages.
Kirigami.ScrollablePage {
    id: page

    title: qsTr("Settings")

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        // --- Account -------------------------------------------------------
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Icon {
                source: "user-identity"
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: Kirigami.Units.iconSizes.huge
                Layout.preferredHeight: Kirigami.Units.iconSizes.huge
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    Layout.fillWidth: true
                    level: 2
                    elide: Text.ElideRight
                    text: agCli.account.length > 0 ? agCli.account : qsTr("Unknown account")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    visible: agCli.authMessage.length > 0
                    wrapMode: Text.WordWrap
                    opacity: 0.7
                    text: agCli.authMessage
                }
            }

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

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        // --- Sub-pages -----------------------------------------------------
        QQC2.ItemDelegate {
            Layout.fillWidth: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "preferences-desktop-theme"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        text: qsTr("Appearance")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Light, dark or the theme of the desktop.")
                        wrapMode: Text.WordWrap
                        opacity: 0.6
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }

                Kirigami.Icon {
                    source: "go-next"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    opacity: 0.6
                }
            }

            onClicked: pageStack.push(Qt.resolvedUrl("AppearanceSettingsPage.qml"))
        }

        QQC2.ItemDelegate {
            Layout.fillWidth: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "preferences-system-network"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        text: qsTr("Network Proxy")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Used for API requests and for Git clone and push.")
                        wrapMode: Text.WordWrap
                        opacity: 0.6
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }

                Kirigami.Icon {
                    source: "go-next"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    opacity: 0.6
                }
            }

            onClicked: pageStack.push(Qt.resolvedUrl("ProxySettingsPage.qml"))
        }

        QQC2.ItemDelegate {
            Layout.fillWidth: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "network-wired"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        text: qsTr("Network")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Git transfer protocol and a read-only connectivity test.")
                        wrapMode: Text.WordWrap
                        opacity: 0.6
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }

                Kirigami.Icon {
                    source: "go-next"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    opacity: 0.6
                }
            }

            onClicked: pageStack.push(Qt.resolvedUrl("NetworkSettingsPage.qml"))
        }

        QQC2.ItemDelegate {
            Layout.fillWidth: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "edit-clone"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        text: qsTr("Clone")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Default directory offered when cloning a repository.")
                        wrapMode: Text.WordWrap
                        opacity: 0.6
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }

                Kirigami.Icon {
                    source: "go-next"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    opacity: 0.6
                }
            }

            onClicked: pageStack.push(Qt.resolvedUrl("CloneSettingsPage.qml"))
        }

        QQC2.ItemDelegate {
            Layout.fillWidth: true

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "preferences-desktop-locale"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                    Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        text: qsTr("Language")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: qsTr("Interface language, applied immediately.")
                        wrapMode: Text.WordWrap
                        opacity: 0.6
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                    }
                }

                Kirigami.Icon {
                    source: "go-next"
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    opacity: 0.6
                }
            }

            onClicked: pageStack.push(Qt.resolvedUrl("LanguageSettingsPage.qml"))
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
