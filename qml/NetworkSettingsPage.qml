import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.ScrollablePage {
    id: page

    title: qsTr("Network")

    property string protocol: settings.gitProtocol
    property var checks: []
    property bool tested: false
    property bool lastRunOk: false

    function statusIcon(status) {
        if (status === "pass")
            return "emblem-success"
        if (status === "fail")
            return "dialog-error"
        if (status === "warn")
            return "dialog-warning"
        return "dialog-information"
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.FormLayout {
            Layout.fillWidth: true

            QQC2.RadioButton {
                Kirigami.FormData.label: qsTr("Git transfer:")
                text: qsTr("HTTPS")
                checked: page.protocol === "https"
                onToggled: if (checked) page.protocol = "https"
            }

            QQC2.RadioButton {
                text: qsTr("SSH")
                checked: page.protocol === "ssh"
                onToggled: if (checked) page.protocol = "ssh"
            }

            QQC2.Label {
                Layout.maximumWidth: Kirigami.Units.gridUnit * 30
                wrapMode: Text.WordWrap
                opacity: 0.6
                text: qsTr("Applies to repositories cloned from now on. Existing clones keep the remote they were cloned with.")
            }

            QQC2.Button {
                text: qsTr("Apply")
                icon.name: "dialog-ok-apply"
                onClicked: {
                    var error = settings.saveNetwork(page.protocol)
                    if (error.length > 0)
                        page.showPassiveNotification(error, "long")
                    else
                        page.showPassiveNotification(qsTr("Network settings saved."))
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Heading {
                Layout.fillWidth: true
                level: 3
                text: qsTr("Connectivity test")
            }

            QQC2.BusyIndicator {
                Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                running: settings.doctorRunning
                visible: running
            }

            QQC2.Button {
                text: qsTr("Test now")
                icon.name: "network-connect"
                enabled: !settings.doctorRunning
                onClicked: settings.runDoctor()
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            opacity: 0.6
            text: qsTr("Runs a read-only check of the local configuration, the API and the network path. No data is modified.")
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: !page.tested && !settings.doctorRunning
            opacity: 0.6
            text: qsTr("Not tested yet.")
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            Repeater {
                model: page.checks

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        Layout.alignment: Qt.AlignTop
                        Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                        source: page.statusIcon(modelData.status)
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: modelData.id + ": " + modelData.message
                        }

                        QQC2.Label {
                            Layout.fillWidth: true
                            visible: text.length > 0
                            wrapMode: Text.WordWrap
                            opacity: 0.6
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            text: modelData.hint || ""
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: settings
        function onDoctorFinished(ok, checks) {
            page.checks = checks
            page.lastRunOk = ok
            page.tested = true
        }
    }
}
