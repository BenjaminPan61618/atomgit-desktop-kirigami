import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

Kirigami.Page {
    id: page

    // Notifications are repository-scoped in the CLI: an explicit
    // owner/repo must be supplied (the CLI's only fallback — the current
    // directory — is meaningless for the desktop app). The default "all
    // repositories" mode aggregates own + starred + watched repos in the
    // bridge (agCli.listAllNotifications).
    property string ownerRepo: ""
    property bool allRepos: true
    readonly property bool canLoad: allRepos || ownerRepo.length > 0
    property bool loading: false

    title: allRepos ? qsTr("Notifications")
                    : qsTr("Notifications — %1").arg(ownerRepo)
    padding: Kirigami.Units.largeSpacing

    function load() {
        if (!page.canLoad)
            return
        page.loading = true
        if (page.allRepos)
            agCli.listAllNotifications()
        else
            agCli.listNotifications(page.ownerRepo)
    }

    actions.main: Kirigami.Action {
        text: qsTr("Refresh")
        icon.name: "view-refresh"
        onTriggered: page.load()
    }

    // Entry 0 is the "all repositories" pseudo-entry; the rest are the
    // user's own repositories, populated once from agCli.listRepos().
    ListModel { id: repoModel }
    ListModel { id: notifModel }

    Connections {
        target: agCli
        function onNotificationsReady(items) {
            notifModel.clear()
            for (var i = 0; i < items.length; i++)
                notifModel.append(items[i])
            page.loading = false
        }
        function onReposReady(repos) {
            if (repoModel.count > 1)
                return // already populated
            for (var i = 0; i < repos.length; i++) {
                var fullName = repos[i].fullName
                if (fullName)
                    repoModel.append({ "text": fullName })
            }
        }
        function onErrorOccurred(op, message) {
            // The global toast already shows the message; just stop spinning.
            if (op === "notifications")
                page.loading = false
        }
        function onAuthOkChanged() {
            if (agCli.authOk) {
                if (repoModel.count <= 1)
                    agCli.listRepos(100)
                if (notifModel.count === 0)
                    page.load()
            }
        }
    }

    Component.onCompleted: {
        repoModel.append({ "text": qsTr("All repositories") })
        // A ListModel added to an already-created ComboBox does not select
        // the first entry by itself, which leaves the closed box blank.
        repoCombo.currentIndex = 0
        if (agCli.available && agCli.authOk) {
            agCli.listRepos(100)
            page.load()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.smallSpacing

        QQC2.ComboBox {
            id: repoCombo
            Layout.fillWidth: true
            model: repoModel
            textRole: "text"
            onCurrentIndexChanged: {
                if (repoModel.count === 0 || currentIndex < 0)
                    return
                var isAll = currentIndex === 0
                var name = repoModel.get(currentIndex).text
                if (isAll === page.allRepos && (isAll || page.ownerRepo === name))
                    return
                page.allRepos = isAll
                page.ownerRepo = isAll ? "" : name
                page.load()
            }
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: page.loading
            visible: running
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: parent.width
            visible: !page.loading && !page.canLoad
            opacity: 0.6
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Open a repository first, then check its notifications here.")
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            visible: !page.loading && page.canLoad && notifModel.count === 0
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
                            text: (model.repo ? model.repo + " · " : "")
                                  + (model.type || "") + " · " + Fmt.date(model.updatedAt)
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
