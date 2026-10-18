import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.20 as Kirigami

// Code tab for RepoDetailPage: a lazily-expanded repository file tree on the
// left plus a README / file preview pane on the right. Listings and file
// contents come from agCli.listRepoContents() / agCli.readRepoFile(); the
// requested path is echoed back by the bridge so responses match requests.
Item {
    id: root

    property string repoFullName: ""
    property string refName: "" // empty = repository default branch
    property string defaultBranch: ""
    property bool loaded: false
    property bool loading: false
    property bool rawMode: false // show rich files (md/html) as plain source
    property string errorText: ""

    // Right pane state.
    property string viewMode: "readme" // "readme" | "file"
    property string readmePath: ""
    property string readmeName: ""
    property string readmeText: ""
    property string pendingReadmePath: ""
    property string previewPath: ""
    property string previewName: ""
    property string previewText: ""
    property string pendingFilePath: ""
    property var dirCache: ({})

    readonly property bool richFile: /\.(md|markdown|html?|htm)$/i.test(previewName)
    readonly property bool htmlFile: /\.x?html?$/i.test(previewName)
    readonly property string effectiveRef:
        refName.length > 0 ? refName : defaultBranch
    // Base for resolving relative image URLs inside markdown/html previews.
    // Kept stable across raw/rendered toggles so the rendered view's loaded
    // images (and the document resource cache) survive the round-trip.
    readonly property string baseUrl: {
        if (repoFullName.length === 0 || !richFile || effectiveRef.length === 0)
            return ""
        var slash = previewPath.lastIndexOf("/")
        var dir = slash > 0 ? previewPath.substring(0, slash + 1) : ""
        return "https://raw.atomgit.com/" + repoFullName + "/raw/" + effectiveRef + "/" + dir
    }
    readonly property string paneTitle:
        viewMode === "readme" ? (readmeName || qsTr("README")) : previewName

    function ensureLoaded() {
        if (!loaded && !loading)
            reload()
    }

    function reload() {
        loading = true
        loaded = false
        errorText = ""
        treeModel.clear()
        dirCache = {}
        readmePath = ""
        readmeName = ""
        readmeText = ""
        pendingReadmePath = ""
        previewPath = ""
        previewName = ""
        previewText = ""
        pendingFilePath = ""
        viewMode = "readme"
        rawMode = false
        syncPreview()
        agCli.listRepoContents(repoFullName, ".", refName)
    }

    function sortEntries(entries) {
        var list = entries.slice()
        list.sort(function(a, b) {
            var ad = a.type === "dir" ? 0 : 1
            var bd = b.type === "dir" ? 0 : 1
            if (ad !== bd)
                return ad - bd
            return String(a.name).localeCompare(String(b.name))
        })
        return list
    }

    function appendRows(entries, depth) {
        for (var i = 0; i < entries.length; i++) {
            var e = entries[i]
            treeModel.append({ name: e.name, path: e.path, type: e.type,
                               size: e.size || 0, depth: depth, expanded: false })
        }
    }

    function insertChildren(parentIndex, entries) {
        var parentDepth = treeModel.get(parentIndex).depth
        treeModel.setProperty(parentIndex, "expanded", true)
        var sorted = sortEntries(entries)
        for (var i = sorted.length - 1; i >= 0; i--) {
            var e = sorted[i]
            treeModel.insert(parentIndex + 1,
                             { name: e.name, path: e.path, type: e.type,
                               size: e.size || 0, depth: parentDepth + 1, expanded: false })
        }
    }

    function indexOfPath(path) {
        for (var i = 0; i < treeModel.count; i++) {
            if (treeModel.get(i).path === path)
                return i
        }
        return -1
    }

    function toggleFolder(rowIndex) {
        var item = treeModel.get(rowIndex)
        if (item.expanded) {
            var i = rowIndex + 1
            while (i < treeModel.count && treeModel.get(i).depth > item.depth)
                treeModel.remove(i)
            treeModel.setProperty(rowIndex, "expanded", false)
            return
        }
        var cached = dirCache[item.path]
        if (cached) {
            insertChildren(rowIndex, cached)
        } else {
            treeModel.setProperty(rowIndex, "expanded", true)
            agCli.listRepoContents(repoFullName, item.path, refName)
        }
    }

    function openFile(path, name, size) {
        if (size > 512 * 1024) {
            errorText = qsTr("%1 is too large to preview.").arg(name)
            return
        }
        viewMode = "file"
        previewPath = path
        previewName = name
        previewText = ""
        pendingFilePath = path
        rawMode = false
        agCli.readRepoFile(repoFullName, path, refName)
    }

    function detectReadme(entries) {
        var candidates = ["readme.md", "readme.markdown", "readme.txt", "readme.rst", "readme"]
        var best = null
        var bestScore = candidates.length
        for (var i = 0; i < entries.length; i++) {
            if (entries[i].type !== "file")
                continue
            var score = candidates.indexOf(String(entries[i].name).toLowerCase())
            if (score >= 0 && score < bestScore) {
                best = entries[i]
                bestScore = score
            }
        }
        if (!best)
            return
        readmePath = best.path
        readmeName = best.name
        pendingReadmePath = best.path
        viewMode = "readme"
        agCli.readRepoFile(repoFullName, best.path, refName)
    }

    function handleContents(path, entries) {
        var sorted = sortEntries(entries)
        dirCache[path] = sorted
        if (path === ".") {
            loading = false
            loaded = true
            appendRows(sorted, 0)
            detectReadme(sorted)
            return
        }
        var parentIndex = indexOfPath(path)
        if (parentIndex >= 0 && !treeModel.get(parentIndex).expanded)
            insertChildren(parentIndex, sorted)
    }

    function handleFile(path, file) {
        var text = (file && file.text !== undefined) ? file.text : ""
        if (path === pendingReadmePath) {
            pendingReadmePath = ""
            readmeText = text
            if (viewMode === "readme") {
                previewPath = readmePath
                previewName = readmeName
                previewText = text
            }
            syncPreview()
            return
        }
        if (path === pendingFilePath) {
            pendingFilePath = ""
            previewText = text
            viewMode = "file"
            syncPreview()
        }
    }

    // QQuickTextEdit does not re-parse existing text when textFormat or
    // baseUrl change, and bindings are re-evaluated lazily — so both
    // properties are assigned imperatively here, before the text. The raw
    // and rendered views are separate TextAreas: toggling rawMode only
    // switches visibility, so rendered content (and its loaded images)
    // is never destroyed or re-parsed on a round-trip.
    function syncPreview() {
        var t = root.viewMode === "readme" ? root.readmeText : root.previewText
        if (plainArea.text !== t)
            plainArea.text = t
        if (root.richFile) {
            var needParse = false
            if (renderArea.baseUrl.toString() !== root.baseUrl) {
                renderArea.baseUrl = root.baseUrl
                needParse = true
            }
            var wantFormat = root.htmlFile ? TextEdit.RichText : TextEdit.MarkdownText
            if (renderArea.textFormat !== wantFormat) {
                renderArea.textFormat = wantFormat
                needParse = true
            }
            if (renderArea.text !== t)
                needParse = true
            if (needParse) {
                renderArea.clear()
                renderArea.text = t
            }
            root.capImages()
            if (!root.rawMode)
                probeHost.pending = root.collectImageUrls(t)
            else
                probeHost.pending = []
        } else {
            probeHost.pending = []
            if (renderArea.text !== "")
                renderArea.clear()
        }
    }

    // QTextDocument's resource cache only holds a 0-width placeholder for
    // images loaded by the text image handler, so natural sizes are probed
    // with offscreen Image elements (which share the engine's pixmap cache,
    // so no double download). As each probe completes, the matching image
    // inside the preview document is capped to the available width.
    function collectImageUrls(text) {
        var urls = []
        var seen = {}
        var re = /!\[[^\]]*\]\(\s*<?([^\s)>]+)/g
        var m
        while ((m = re.exec(text)) !== null) {
            var u = m[1]
            if (/^https?:/i.test(u)) {
                // absolute
            } else if (root.baseUrl.length === 0 || u.indexOf(":") >= 0) {
                continue
            } else if (u.indexOf("/") === 0) {
                var base = root.baseUrl
                var origin = base.substring(0, base.indexOf("/", base.indexOf("://") + 3))
                u = origin + u
            } else {
                u = root.baseUrl + u
            }
            if (!seen[u]) {
                seen[u] = 1
                urls.push(u)
            }
        }
        return urls
    }

    function capImages() {
        if (renderArea.textDocument && renderArea.width > 0)
            agCli.capImageWidth(renderArea.textDocument,
                                Math.max(200, renderArea.width - 2 * Kirigami.Units.largeSpacing))
    }

    onViewModeChanged: syncPreview()

    // Offscreen probe images: report natural widths so oversized preview
    // images can be capped once loaded.
    Item {
        id: probeHost
        visible: false
        width: 0
        height: 0
        property var pending: []

        Repeater {
            model: probeHost.pending

            Image {
                asynchronous: true
                cache: true
                source: modelData
                onStatusChanged: {
                    if (status === Image.Ready && implicitWidth > 0
                            && renderArea.width > 0 && renderArea.visible) {
                        agCli.capImageWidth(renderArea.textDocument,
                                            Math.max(200, renderArea.width - 2 * Kirigami.Units.largeSpacing),
                                            source, implicitWidth)
                    }
                    // Probes are replaced on the next syncPreview(); the
                    // engine pixmap cache keeps the downloaded data warm.
                }
            }
        }
    }

    Connections {
        target: agCli
        function onContentsReady(repo, path, entries) {
            if (repo !== root.repoFullName)
                return
            if (path === "." || root.indexOfPath(path) >= 0 || root.dirCache[path] !== undefined)
                root.handleContents(path, entries)
        }
        function onFileReady(repo, path, file) {
            if (repo !== root.repoFullName)
                return
            root.handleFile(path, file)
        }
        function onErrorOccurred(op, message) {
            if (op === "contents" || op === "file") {
                root.loading = false
                root.pendingReadmePath = ""
                root.pendingFilePath = ""
                root.errorText = message
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            visible: root.errorText.length > 0
            type: Kirigami.MessageType.Error
            text: root.errorText
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // File tree pane.
            ColumnLayout {
                Layout.preferredWidth: Kirigami.Units.gridUnit * 24
                Layout.maximumWidth: Kirigami.Units.gridUnit * 40
                Layout.fillHeight: true
                Layout.margins: Kirigami.Units.largeSpacing
                spacing: Kirigami.Units.smallSpacing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        elide: Text.ElideRight
                        opacity: 0.7
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                        text: root.refName.length > 0
                              ? qsTr("Ref: %1").arg(root.refName)
                              : qsTr("Default branch")
                    }
                    QQC2.ToolButton {
                        icon.name: "view-refresh"
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.text: qsTr("Refresh")
                        onClicked: root.reload()
                    }
                }

                QQC2.BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    running: root.loading
                    visible: running
                }

                QQC2.Label {
                    Layout.alignment: Qt.AlignHCenter
                    visible: root.loaded && treeModel.count === 0 && !root.loading
                    opacity: 0.6
                    text: qsTr("No files.")
                }

                ListView {
                    id: treeView
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: ListModel { id: treeModel }
                    spacing: 0

                    delegate: QQC2.ItemDelegate {
                        width: ListView.view.width
                        height: Kirigami.Units.gridUnit * 1.8
                        leftPadding: Kirigami.Units.smallSpacing
                                     + (model.depth || 0) * Kirigami.Units.largeSpacing
                        icon.name: model.type === "dir"
                                   ? (model.expanded ? "folder-open" : "folder")
                                   : "text-x-generic"
                        text: model.name
                        highlighted: root.viewMode === "readme"
                                     ? model.path === root.readmePath
                                     : model.path === root.previewPath

                        onClicked: {
                            if (model.type === "dir")
                                root.toggleFolder(index)
                            else
                                root.openFile(model.path, model.name, model.size)
                        }
                    }

                    QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
                }
            }

            Kirigami.Separator {
                Layout.fillHeight: true
            }

            // README / file preview pane.
            ColumnLayout {
                Layout.fillWidth: true
                // Its content items are plain anchored Items (implicit width 0),
                // so give the layout an explicit preferred width to distribute
                // from; fillWidth still lets it take the remaining space.
                Layout.preferredWidth: Kirigami.Units.gridUnit * 30
                Layout.minimumWidth: Kirigami.Units.gridUnit * 16
                Layout.fillHeight: true
                Layout.margins: Kirigami.Units.largeSpacing
                spacing: Kirigami.Units.smallSpacing

                // Anchored layout: a RowLayout here could overflow its cell
                // (title + buttons), so position children explicitly.
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(titleLabel.implicitHeight,
                                                     backButton.visible ? backButton.implicitHeight : 0,
                                                     toggleButton.visible ? toggleButton.implicitHeight : 0)

                    QQC2.ToolButton {
                        id: backButton
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.viewMode === "file" && root.readmePath.length > 0
                        icon.name: "go-previous"
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.text: qsTr("Back to README")
                        onClicked: {
                            root.viewMode = "readme"
                            root.previewPath = root.readmePath
                            root.previewName = root.readmeName
                            root.previewText = root.readmeText
                            root.rawMode = false
                        }
                    }

                    QQC2.Label {
                        id: titleLabel
                        anchors.left: backButton.visible ? backButton.right : parent.left
                        anchors.leftMargin: backButton.visible ? Kirigami.Units.smallSpacing : 0
                        anchors.right: toggleButton.visible ? toggleButton.left
                                      : busyIndicator.visible ? busyIndicator.left : parent.right
                        anchors.rightMargin: Kirigami.Units.smallSpacing
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideMiddle
                        font.bold: true
                        text: root.paneTitle
                    }

                    QQC2.ToolButton {
                        id: toggleButton
                        anchors.right: busyIndicator.visible ? busyIndicator.left : parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.richFile && root.previewText.length > 0
                        text: root.rawMode ? qsTr("Rendered") : qsTr("Raw")
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.text: qsTr("Toggle rendered/raw view")
                        onClicked: root.rawMode = !root.rawMode
                    }

                    QQC2.BusyIndicator {
                        id: busyIndicator
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.pendingReadmePath.length > 0
                                 || root.pendingFilePath.length > 0
                        width: Kirigami.Units.gridUnit
                        height: width
                    }
                }

                QQC2.Label {
                    Layout.alignment: Qt.AlignHCenter
                    visible: root.viewMode === "readme"
                             && root.readmePath.length === 0
                             && root.pendingReadmePath.length === 0
                             && root.loaded
                    opacity: 0.6
                    text: qsTr("No README found.")
                }

                // Two stacked views: rendered (md/html) and raw source.
                // Only visibility toggles, so rendered images persist.
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    QQC2.ScrollView {
                        anchors.fill: parent
                        visible: !(root.richFile && !root.rawMode)

                        QQC2.TextArea {
                            id: plainArea
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            textFormat: TextEdit.PlainText
                            persistentSelection: false
                            onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                        }
                    }

                    QQC2.ScrollView {
                        anchors.fill: parent
                        visible: root.richFile && !root.rawMode

                        QQC2.TextArea {
                            id: renderArea
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            persistentSelection: false
                            // textFormat / baseUrl are assigned in syncPreview().
                            onWidthChanged: if (root.richFile && !root.rawMode) root.capImages()
                            onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                        }
                    }
                }
            }
        }
    }
}
