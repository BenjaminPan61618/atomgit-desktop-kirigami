import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

Kirigami.Page {
    id: page

    property var repo
    property bool pendingLink: false

    title: (repo && repo.fullName) ? repo.fullName : qsTr("Repository")
    padding: 0

    actions.main: Kirigami.Action {
        text: qsTr("Local Changes")
        icon.name: "vcs-diff"
        onTriggered: page.openLocalChanges()
    }

    actions.right: Kirigami.Action {
        text: qsTr("Clone")
        icon.name: page.cloneJustDone ? "dialog-ok" : "edit-clone"
        onTriggered: cloneDialog.openFor(page.repo.fullName)
    }

    actions.contextualActions: [
        Kirigami.Action {
            text: qsTr("More")
            icon.name: "overflow-menu"
            Kirigami.Action {
                text: qsTr("Open in Browser")
                icon.name: "internet-web-browser"
                onTriggered: agCli.browse(page.repo.url)
            }
            Kirigami.Action {
                text: qsTr("Copy Link")
                icon.name: "edit-copy"
                onTriggered: {
                    agCli.copyToClipboard(page.repo.url)
                    showPassiveNotification(qsTr("Repository link copied."), "short")
                }
            }
        }
    ]

    function pushChanges(path) {
        pageStack.push(Qt.resolvedUrl("ChangesPage.qml"),
                       { "repoFullName": page.repo.fullName, "repoPath": path })
    }

    function openLocalChanges() {
        var path = agCli.localPathFor(page.repo.fullName)
        if (path.length > 0 && agCli.localPathExists(path)) {
            page.pushChanges(path)
            return
        }
        if (path.length > 0)
            showPassiveNotification(qsTr("The recorded local path no longer exists. Link the repository folder again."), "long")
        var picked = agCli.pickLocalRepoDir()
        if (picked.length === 0)
            return
        page.pendingLink = true
        agCli.linkLocalPath(page.repo.fullName, picked)
    }

    Connections {
        target: agCli
        function onRepoReady(data) {
            // Merge the fresh repo view (stars, forks, issues, …) into the
            // possibly-minimal repo object passed from a list page.
            if (!page.repo || data.fullName !== page.repo.fullName)
                return
            var merged = {}
            for (var k in page.repo)
                merged[k] = page.repo[k]
            for (var k2 in data)
                merged[k2] = data[k2]
            page.repo = merged
        }
        function onLocalPathLinked(fullName, ok, message) {
            if (!page.pendingLink || !page.repo || fullName !== page.repo.fullName)
                return
            page.pendingLink = false
            if (ok)
                page.pushChanges(message)
            else
                showPassiveNotification(message, "long")
        }
    }

    function loadCurrentTab() {
        var item = swipe.itemAt(swipe.currentIndex)
        if (item)
            item.ensureLoaded()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.largeSpacing
            spacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: (page.repo && page.repo.description) ? page.repo.description : ""
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                opacity: 0.8
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing

                QQC2.Label {
                    text: "★ " + ((page.repo && page.repo.stars) || 0)
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
                QQC2.Label {
                    text: qsTr("Forks: %1").arg((page.repo && page.repo.forks) || 0)
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
                QQC2.Label {
                    text: qsTr("Open issues: %1").arg((page.repo && page.repo.openIssues) || 0)
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
                QQC2.Label {
                    visible: text.length > 0
                    text: (page.repo && page.repo.language) ? page.repo.language : ""
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
                QQC2.Label {
                    visible: text.indexOf("%1") < 0
                    text: (page.repo && page.repo.defaultBranch)
                          ? qsTr("Default branch: %1").arg(page.repo.defaultBranch) : ""
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
                Item { Layout.fillWidth: true }
                QQC2.Label {
                    text: qsTr("Updated %1").arg(Fmt.date(page.repo ? page.repo.updatedAt : ""))
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    opacity: 0.7
                }
            }
        }

        QQC2.TabBar {
            id: tabBar
            Layout.fillWidth: true

            QQC2.TabButton { text: qsTr("Code") }
            QQC2.TabButton { text: qsTr("Pull Requests") }
            QQC2.TabButton { text: qsTr("Issues") }
            QQC2.TabButton { text: qsTr("Commits") }
            QQC2.TabButton { text: qsTr("Branches") }
            QQC2.TabButton { text: qsTr("Releases") }
        }

        QQC2.SwipeView {
            id: swipe
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            currentIndex: tabBar.currentIndex
            onCurrentIndexChanged: page.loadCurrentTab()

            CodeTab {
                id: codeTab
                repoFullName: (page.repo && page.repo.fullName) ? page.repo.fullName : ""
                defaultBranch: (page.repo && page.repo.defaultBranch) ? page.repo.defaultBranch : ""
            }

            ListTab {
                id: prsTab
                opKey: "prs"
                stateOptions: ["open", "merged", "closed", "all"]
                emptyText: qsTr("No pull requests.")
                onRequestLoad: function(state) { agCli.listPullRequests(page.repo.fullName, state) }
                Connections {
                    target: agCli
                    function onPullRequestsReady(items) { prsTab.setItems(items) }
                }
            }

            ListTab {
                id: issuesTab
                opKey: "issues"
                stateOptions: ["open", "closed", "all"]
                emptyText: qsTr("No issues.")
                onRequestLoad: function(state) { agCli.listIssues(page.repo.fullName, state) }
                Connections {
                    target: agCli
                    function onIssuesReady(items) { issuesTab.setItems(items) }
                }
            }

            ListTab {
                id: commitsTab
                opKey: "commits"
                emptyText: qsTr("No commits.")
                onRequestLoad: function(state) { agCli.listCommits(page.repo.fullName) }
                Connections {
                    target: agCli
                    function onCommitsReady(items) { commitsTab.setItems(items) }
                }
            }

            ListTab {
                id: branchesTab
                opKey: "branches"
                emptyText: qsTr("No branches.")
                onRequestLoad: function(state) { agCli.listBranches(page.repo.fullName) }
                Connections {
                    target: agCli
                    function onBranchesReady(items) { branchesTab.setItems(items) }
                }
            }

            ListTab {
                id: releasesTab
                opKey: "releases"
                baseUrl: (page.repo && page.repo.url) ? page.repo.url + "/releases" : ""
                emptyText: qsTr("No releases.")
                onRequestLoad: function(state) { agCli.listReleases(page.repo.fullName) }
                Connections {
                    target: agCli
                    function onReleasesReady(items) { releasesTab.setItems(items) }
                }
            }
        }
    }

    Component.onCompleted: {
        if (page.repo && page.repo.fullName) {
            agCli.viewRepo(page.repo.fullName)
            applicationWindow().lastRepoFullName = page.repo.fullName
        }
        page.loadCurrentTab()
    }

    CloneDialog { id: cloneDialog }

    // Briefly swap the Clone button icon to a check mark after a successful clone.
    property bool cloneJustDone: false

    Connections {
        target: cloneDialog
        function onCloneSucceeded() {
            page.cloneJustDone = true
            cloneDoneTimer.restart()
        }
    }

    Timer {
        id: cloneDoneTimer
        interval: 2500
        onTriggered: page.cloneJustDone = false
    }
}
