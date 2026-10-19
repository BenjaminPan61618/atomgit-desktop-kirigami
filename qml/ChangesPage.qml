import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.Page {
    id: page
    property string repoFullName: ""
    property string repoPath: ""
    title: qsTr("Changes — %1").arg(page.repoFullName)

    property string currentDiffPath: ""
    property string errorText: ""
    property bool filesCollapsed: false
    property int unmergedCount: 0

    function checkedPaths() {
        var out = []
        for (var i = 0; i < fileModel.count; i++) {
            var item = fileModel.get(i)
            if (item.checked)
                out.push(item.path)
        }
        return out
    }

    function checkedCount() {
        return checkedPaths().length
    }

    function statusLetter(item) {
        if (item.untracked)
            return "?"
        if (item.staged)
            return item.x
        return item.y
    }

    Component.onCompleted: {
        git.openRepo(page.repoPath)
    }

    Connections {
        target: git
        function onStatusReady(files) {
            fileModel.clear()
            var unmerged = 0
            for (var i = 0; i < files.length; i++) {
                var f = files[i]
                if (f.x === "U" || f.y === "U")
                    unmerged++
                fileModel.append({
                    "path": f.path, "x": f.x, "y": f.y,
                    "untracked": f.untracked, "staged": f.staged,
                    "checked": true
                })
            }
            page.unmergedCount = unmerged
            page.errorText = ""
            if (files.length > 0) {
                page.currentDiffPath = files[0].path
                git.loadDiff(files[0].path, files[0].staged, files[0].untracked)
            } else {
                page.currentDiffPath = ""
                diffView.text = ""
            }
        }
        function onDiffReady(path, text) {
            if (path === page.currentDiffPath || page.currentDiffPath === "") {
                page.currentDiffPath = path
                diffView.text = text.length > 0 ? text : qsTr("(no changes to display)")
            }
        }
        function onOpFinished(op, ok, message) {
            if (op === "status") {
                if (!ok)
                    page.errorText = message
                return
            }
            if (ok) {
                if (op === "commit")
                    summaryField.text = ""
                showPassiveNotification(message || qsTr("%1 finished.").arg(op))
            } else {
                showPassiveNotification(message || qsTr("%1 failed.").arg(op), "long")
            }
        }
        function onCredentialsNeeded(op, isRetry) {
            credDialog.op = op
            credDialog.showRetryHint = isRetry
            credDialog.open()
        }
        function onGpgPassphraseNeeded(op, isRetry) {
            gpgDialog.showRetryHint = isRetry
            gpgDialog.open()
        }
    }

    QQC2.Dialog {
        id: credDialog
        property string op: "push"
        property bool showRetryHint: false
        title: qsTr("Authentication required")
        modal: true
        standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel
        width: Math.min(parent.width - Kirigami.Units.gridUnit * 4,
                        Kirigami.Units.gridUnit * 24)

        function updateOk() {
            standardButton(QQC2.Dialog.Ok).enabled =
                userField.text.trim().length > 0 && passField.text.length > 0
        }

        onOpened: {
            userField.text = ""
            passField.text = ""
            standardButton(QQC2.Dialog.Ok).enabled = false
            userField.forceActiveFocus()
        }
        onAccepted: {
            if (op === "pull")
                git.pullWithCredentials(userField.text.trim(), passField.text)
            else
                git.pushWithCredentials(userField.text.trim(), passField.text)
        }
        onRejected: showPassiveNotification(qsTr("Authentication cancelled."), "short")

        contentItem: ColumnLayout {
            spacing: Kirigami.Units.smallSpacing
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: credDialog.showRetryHint
                type: Kirigami.MessageType.Error
                text: qsTr("Authentication failed. Check your credentials and try again.")
            }
            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("The remote requires authentication. Enter your username and password (or access token).")
            }
            QQC2.TextField {
                id: userField
                Layout.fillWidth: true
                placeholderText: qsTr("Username")
                onTextChanged: credDialog.updateOk()
                onAccepted: passField.forceActiveFocus()
            }
            QQC2.TextField {
                id: passField
                Layout.fillWidth: true
                placeholderText: qsTr("Password or access token")
                echoMode: TextInput.Password
                onTextChanged: credDialog.updateOk()
                onAccepted: credDialog.accept()
            }
        }
    }

    QQC2.Dialog {
        id: gpgDialog
        property bool showRetryHint: false
        title: qsTr("GPG passphrase required")
        modal: true
        standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel
        width: Math.min(parent.width - Kirigami.Units.gridUnit * 4,
                        Kirigami.Units.gridUnit * 24)

        onOpened: {
            gpgPassField.text = ""
            standardButton(QQC2.Dialog.Ok).enabled = false
            gpgPassField.forceActiveFocus()
        }
        onAccepted: git.commitWithGpgPassphrase(gpgPassField.text)
        onRejected: showPassiveNotification(
            qsTr("Commit cancelled: GPG passphrase required."), "short")

        contentItem: ColumnLayout {
            spacing: Kirigami.Units.smallSpacing
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: gpgDialog.showRetryHint
                type: Kirigami.MessageType.Error
                text: qsTr("Signing failed. Check the passphrase and try again.")
            }
            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("This commit is GPG-signed. Enter the passphrase of your GPG key to sign it.")
            }
            QQC2.TextField {
                id: gpgPassField
                Layout.fillWidth: true
                placeholderText: qsTr("GPG key passphrase")
                echoMode: TextInput.Password
                onTextChanged: gpgDialog.standardButton(QQC2.Dialog.Ok).enabled = text.length > 0
                onAccepted: gpgDialog.accept()
            }
        }
    }

    ListModel { id: fileModel }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.smallSpacing

        // Branch / ahead-behind / pull-push bar
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.ToolButton {
                id: filesToggle
                icon.name: page.filesCollapsed ? "sidebar-expand" : "sidebar-collapse"
                QQC2.ToolTip.visible: filesToggle.hovered
                QQC2.ToolTip.text: page.filesCollapsed ? qsTr("Show file list") : qsTr("Hide file list")
                onClicked: page.filesCollapsed = !page.filesCollapsed
            }
            Kirigami.Icon {
                source: "vcs-branch"
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
            }
            QQC2.Label {
                text: git.branch || "—"
                font.bold: true
            }
            QQC2.Label {
                visible: git.ahead > 0
                text: qsTr("↑ %1 ahead").arg(git.ahead)
                color: Kirigami.Theme.positiveTextColor
            }
            QQC2.Label {
                visible: git.behind > 0
                text: qsTr("↓ %1 behind").arg(git.behind)
                color: Kirigami.Theme.negativeTextColor
            }
            QQC2.Label {
                visible: git.behind < 0
                text: qsTr("Not published yet")
                color: Kirigami.Theme.disabledTextColor
            }
            Item { Layout.fillWidth: true }
            QQC2.BusyIndicator {
                running: git.busy
                visible: running
                Layout.preferredWidth: Kirigami.Units.iconSizes.small
                Layout.preferredHeight: Kirigami.Units.iconSizes.small
            }
            QQC2.Button {
                icon.name: "view-refresh"
                text: qsTr("Refresh")
                flat: true
                onClicked: git.refresh()
            }
            QQC2.Button {
                icon.name: "go-down"
                text: qsTr("Pull")
                enabled: !git.busy && git.behind !== 0
                onClicked: git.pull()
            }
            QQC2.Button {
                icon.name: "go-up"
                text: qsTr("Push")
                enabled: !git.busy && (git.ahead > 0 || git.behind < 0)
                onClicked: git.push()
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.errorText.length > 0
            type: Kirigami.MessageType.Error
            text: page.errorText
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.unmergedCount > 0
            type: Kirigami.MessageType.Warning
            text: qsTr("%1 file(s) have unresolved merge conflicts. Resolve them, then commit.")
                  .arg(page.unmergedCount)
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Kirigami.Units.smallSpacing

            // Changed files list
            ColumnLayout {
                visible: !page.filesCollapsed
                // Bind to the page width, NOT parent.width: a preferredWidth
                // derived from the enclosing RowLayout's own width is a
                // layout dependency cycle (aborts rearrange, leaves a broken
                // layout in narrow windows).
                Layout.preferredWidth: page.width * 0.38
                // Keep the list usable when the page gets narrow (PageRow
                // side-by-side): squeeze the diff view instead.
                Layout.minimumWidth: Kirigami.Units.gridUnit * 12
                Layout.fillHeight: true
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    QQC2.CheckBox {
                        id: selectAllBox
                        checked: true
                        onToggled: {
                            for (var i = 0; i < fileModel.count; i++)
                                fileModel.setProperty(i, "checked", checked)
                        }
                    }
                    QQC2.Label {
                        text: qsTr("%1 changed file(s)").arg(fileModel.count)
                        font.bold: true
                        Layout.fillWidth: true
                    }
                }

                ListView {
                    id: fileList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: fileModel
                    QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

                    delegate: QQC2.ItemDelegate {
                        width: fileList.width
                        highlighted: page.currentDiffPath === model.path
                        onClicked: {
                            page.currentDiffPath = model.path
                            git.loadDiff(model.path, model.staged, model.untracked)
                        }
                        contentItem: RowLayout {
                            spacing: Kirigami.Units.smallSpacing
                            QQC2.CheckBox {
                                checked: model.checked
                                onToggled: fileModel.setProperty(index, "checked", checked)
                            }
                            QQC2.Label {
                                text: page.statusLetter(model)
                                font.bold: true
                                font.family: "monospace"
                                color: model.untracked ? Kirigami.Theme.positiveTextColor
                                     : model.y === "D" || model.x === "D" ? Kirigami.Theme.negativeTextColor
                                     : Kirigami.Theme.textColor
                                Layout.preferredWidth: Kirigami.Units.gridUnit
                            }
                            QQC2.Label {
                                text: model.path
                                elide: QQC2.Label.ElideMiddle
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }

            Kirigami.Separator {
                visible: !page.filesCollapsed
                Layout.fillHeight: true
                Layout.preferredWidth: 1
            }

            // Diff view
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                QQC2.Label {
                    text: page.currentDiffPath
                    font.bold: true
                    elide: QQC2.Label.ElideMiddle
                    Layout.fillWidth: true
                    visible: text.length > 0
                }
                QQC2.ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    QQC2.TextArea {
                        id: diffView
                        readOnly: true
                        font.family: "monospace"
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize - 1
                        wrapMode: QQC2.TextArea.NoWrap
                        selectByMouse: true
                        // With NoWrap the document's ideal width (and a long
                        // diff's height) would blow up the ScrollView's
                        // implicit size and squeeze the file list out in
                        // narrow windows. Zero it out; scrollbars handle
                        // the overflow.
                        implicitWidth: 1
                        implicitHeight: 1
                    }
                }
            }
        }

        Kirigami.Separator { Layout.fillWidth: true }

        // Commit area
        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            QQC2.TextField {
                id: summaryField
                Layout.fillWidth: true
                placeholderText: qsTr("Summary (required)")
                onAccepted: commitButton.clicked()
            }
            QQC2.Button {
                id: commitButton
                text: qsTr("Commit to %1").arg(git.branch || "?")
                icon.name: "dialog-ok-apply"
                enabled: summaryField.text.trim().length > 0 && page.checkedCount() > 0 && !git.busy
                onClicked: git.commit(summaryField.text.trim(), page.checkedPaths())
            }
        }
    }
}
