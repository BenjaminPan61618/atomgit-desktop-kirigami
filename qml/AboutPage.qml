import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.Page {
    id: page

    title: qsTr("About")
    padding: Kirigami.Units.gridUnit

    property bool sysExpanded: false

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 40)
        spacing: Kirigami.Units.largeSpacing

        Image {
            Layout.alignment: Qt.AlignHCenter
            source: "qrc:/icons/ag-desktop-kirigami.png"
            sourceSize.width: Kirigami.Units.iconSizes.enormous
            sourceSize.height: Kirigami.Units.iconSizes.enormous
            Layout.preferredWidth: Kirigami.Units.iconSizes.enormous
            Layout.preferredHeight: Kirigami.Units.iconSizes.enormous
            fillMode: Image.PreserveAspectFit
        }

        Kirigami.Heading {
            Layout.alignment: Qt.AlignHCenter
            text: "AtomGit Desktop"
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Version %1").arg(appVersion)
            opacity: 0.7
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("A simple desktop frontend for the ag-cli command line tool.")
        }

        QQC2.Button {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("AtomGit Website")
            icon.source: "qrc:/icons/atomgit.png"
            icon.width: Kirigami.Units.iconSizes.smallMedium
            icon.height: Kirigami.Units.iconSizes.smallMedium
            onClicked: agCli.browse("https://atomgit.com")
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Licensed under the <a href=\"http://license.coscl.org.cn/MulanPSL2\">Mulan PSL v2</a>")
            opacity: 0.7
            linkColor: Kirigami.Theme.linkColor
            onLinkActivated: agCli.browse(link)
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                acceptedButtons: Qt.NoButton
            }
        }

        QQC2.ToolButton {
            Layout.alignment: Qt.AlignHCenter
            icon.name: page.sysExpanded ? "collapse" : "expand"
            text: qsTr("System information")
            onClicked: page.sysExpanded = !page.sysExpanded
        }

        GridLayout {
            visible: page.sysExpanded
            Layout.alignment: Qt.AlignHCenter
            columns: 2
            columnSpacing: Kirigami.Units.largeSpacing
            rowSpacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: qsTr("Qt version:")
                opacity: 0.6
            }
            QQC2.Label {
                Layout.maximumWidth: Kirigami.Units.gridUnit * 28
                text: qtVersion
                elide: Text.ElideRight
            }

            QQC2.Label {
                visible: git.gitVersion.length > 0
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: qsTr("git version:")
                opacity: 0.6
            }
            QQC2.Label {
                visible: git.gitVersion.length > 0
                Layout.maximumWidth: Kirigami.Units.gridUnit * 28
                text: git.gitVersion
                elide: Text.ElideRight
            }

            QQC2.Label {
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: qsTr("Operating system:")
                opacity: 0.6
            }
            QQC2.Label {
                Layout.maximumWidth: Kirigami.Units.gridUnit * 28
                text: osInfo
                elide: Text.ElideRight
            }

            QQC2.Label {
                visible: agCli.available
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: qsTr("CLI version:")
                opacity: 0.6
            }
            QQC2.Label {
                visible: agCli.available
                Layout.maximumWidth: Kirigami.Units.gridUnit * 28
                text: agCli.version
                elide: Text.ElideRight
            }

            QQC2.Label {
                visible: agCli.available && agCli.cliPath.length > 0
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: qsTr("CLI path:")
                opacity: 0.6
            }
            QQC2.Label {
                visible: agCli.available && agCli.cliPath.length > 0
                Layout.maximumWidth: Kirigami.Units.gridUnit * 28
                text: agCli.cliPath
                elide: Text.ElideMiddle
                opacity: 0.8
            }
        }
    }
}
