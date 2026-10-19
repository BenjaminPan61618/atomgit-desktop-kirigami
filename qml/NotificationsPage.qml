import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

Kirigami.Page {
    id: page

    // Notifications are repository-scoped in the CLI: an explicit
    // owner/repo must be supplied (the CLI's only fallback — the current
    // directory — is meaningless for the desktop app). Default to the most
    // recently opened repository.
    property string ownerRepo: ""
    readonly property bool hasRepo: ownerRepo.length > 0
    property bool loading: false

    title: hasRepo ? qsTr("Notifications — %1").arg(ownerRepo)
                   : qsTr("Notifications")
    padding: Kirigami.Units.largeSpacing

    function load() {
        if (!page.hasRepo)
            return
        page.loading = true
        agCli.listNotifications(page.ownerRepo)
    }

    actions.main: Kirigami.Action {
        text: qsTr("Refresh")
        icon.name: "view-refresh"
        onTriggered: page.load()
    }

    ListModel { id: notifModel }

    Connections {
        target: agCli
        function onNotificationsReady(items) {
            notifModel.clear()
            for (var i = 0; i < items.length; i++)
                notifModel.append(items[i])
            page.loading = false
        }
        function onErrorOccurred(op, message) {
            // The global toast already shows the message; just stop spinning.
            if (op === "notifications")
                page.loading = false
        }
        function onAuthOkChanged() {
            if (agCli.authOk && notifModel.count === 0)
                page.load()
        }
    }

    Component.onCompleted: {
        page.ownerRepo = applicationWindow().lastRepoFullName || ""
        if (agCli.available && agCli.authOk)
            page.load()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.smallSpacing

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: page.loading
            visible: running
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: parent.width
            visible: !page.loading && !page.hasRepo
            opacity: 0.6
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Open a repository first, then check its notifications here.")
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            visible: !page.loading && page.hasRepo && notifModel.count === 0
            opacity: 0.6
            text: qsTr("No notifications.")
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: notifModel
            spacing: Kirigami.Units.smallSpacing

            delegate: QQC2.ItemDelegate {
                width: ListView.view.width

                contentItem: RowLayout {
                    spacing: Kirigami.Units.smallSpacing

                    Kirigami.Icon {
                        Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                        source: model.unread ? "mail-unread" : "mail-read"
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: model.subject || ""
                            font.bold: model.unread === true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: (model.type || "") + " · " + Fmt.date(model.updatedAt)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.7
                            elide: Text.ElideRight
                        }
                    }
                }

                onClicked: {
                    if (model.url)
                        agCli.browse(model.url)
                }
            }

            QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
        }
    }
}
