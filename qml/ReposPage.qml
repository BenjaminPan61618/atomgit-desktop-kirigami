import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

Kirigami.Page {
    id: page

    title: qsTr("Repositories")
    padding: Kirigami.Units.largeSpacing

    property bool loading: false
    property string lastQuery: ""
    property string errorText: ""
    // Which collection is shown: "mine", "starred" or "watching".
    property string mode: "mine"

    function load() {
        page.loading = true
        page.errorText = ""
        if (page.mode === "starred")
            agCli.listStarred(100)
        else if (page.mode === "watching")
            agCli.listWatching(100)
        else if (page.lastQuery.length > 0)
            agCli.searchRepos(page.lastQuery)
        else
            agCli.listRepos(100)
    }

    function setMode(mode) {
        if (page.mode === mode)
            return
        page.mode = mode
        repoModel.clear()
        page.load()
    }

    actions.main: Kirigami.Action {
        text: qsTr("Refresh")
        icon.name: "view-refresh"
        onTriggered: page.load()
    }

    ListModel { id: repoModel }

    Connections {
        target: agCli
        function onReposReady(repos) {
            if (page.mode !== "mine")
                return
            repoModel.clear()
            for (var i = 0; i < repos.length; i++)
                repoModel.append(repos[i])
            page.loading = false
        }
        function onStarredReady(repos) {
            if (page.mode !== "starred")
                return
            repoModel.clear()
            for (var i = 0; i < repos.length; i++)
                repoModel.append(repos[i])
            page.loading = false
        }
        function onWatchingReady(repos) {
            if (page.mode !== "watching")
                return
            repoModel.clear()
            for (var i = 0; i < repos.length; i++)
                repoModel.append(repos[i])
            page.loading = false
        }
        function onAuthOkChanged() {
            if (agCli.authOk && repoModel.count === 0)
                page.load()
        }
        function onErrorOccurred(op, message) {
            if (op === "repos" || op === "starred" || op === "watching") {
                page.loading = false
                page.errorText = message
            }
        }
    }

    Component.onCompleted: {
        if (agCli.available && agCli.authOk)
            page.load()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.ButtonGroup { id: scopeGroup }

            QQC2.Button {
                text: qsTr("My Repos")
                checkable: true
                checked: page.mode === "mine"
                QQC2.ButtonGroup.group: scopeGroup
                onToggled: page.setMode("mine")
            }
            QQC2.Button {
                text: qsTr("Starred")
                icon.name: "bookmarks"
                checkable: true
                checked: page.mode === "starred"
                QQC2.ButtonGroup.group: scopeGroup
                onToggled: page.setMode("starred")
            }
            QQC2.Button {
                text: qsTr("Watching")
                icon.name: "eye"
                checkable: true
                checked: page.mode === "watching"
                QQC2.ButtonGroup.group: scopeGroup
                onToggled: page.setMode("watching")
            }

            Kirigami.SearchField {
                id: searchField
                Layout.fillWidth: true
                visible: page.mode === "mine"
                placeholderText: qsTr("Search repositories…")
                onAccepted: {
                    page.lastQuery = text.trim()
                    page.load()
                }
            }
            Item { Layout.fillWidth: true; visible: page.mode !== "mine" }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.errorText.length > 0
            type: Kirigami.MessageType.Error
            text: page.errorText
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: page.loading
            visible: running
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            visible: !page.loading && repoModel.count === 0
            opacity: 0.6
            text: {
                if (page.mode === "starred")
                    return qsTr("No starred repositories.")
                if (page.mode === "watching")
                    return qsTr("No watched repositories.")
                return page.lastQuery.length > 0 ? qsTr("No repositories found.") : qsTr("You have no repositories yet.")
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: repoModel
            spacing: Kirigami.Units.smallSpacing

            delegate: QQC2.ItemDelegate {
                width: ListView.view.width

                contentItem: ColumnLayout {
                    spacing: 2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: model.fullName || model.name || ""
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        QQC2.Label {
                            visible: model.visibility && model.visibility !== "public"
                            text: model.visibility || ""
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.neutralTextColor
                        }

                        QQC2.ToolButton {
                            icon.name: "edit-clone"
                            QQC2.ToolTip.visible: hovered
                            QQC2.ToolTip.text: qsTr("Clone")
                            onClicked: cloneDialog.openFor(model.fullName)
                        }
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: model.description || ""
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                        opacity: 0.8
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.largeSpacing

                        QQC2.Label {
                            visible: text.length > 0
                            text: model.language || ""
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.6
                        }
                        // Starred/watching entries only carry id/fullName/url,
                        // so stats rows are only meaningful in "mine" mode.
                        QQC2.Label {
                            visible: page.mode === "mine"
                            text: "★ " + (model.stars || 0)
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.6
                        }
                        QQC2.Label {
                            visible: page.mode === "mine"
                            text: qsTr("Updated %1").arg(Fmt.date(model.updatedAt))
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            opacity: 0.6
                        }
                        Item { Layout.fillWidth: true }
                    }
                }

                onClicked: pageStack.push(Qt.resolvedUrl("RepoDetailPage.qml"), { "repo": repoModel.get(index) })
            }

            QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
        }
    }

    CloneDialog { id: cloneDialog }
}
