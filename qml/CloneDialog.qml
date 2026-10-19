import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import QtQuick.Dialogs 1.3
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

QQC2.Dialog {
    id: dialog

    property string repo: ""
    property bool cloning: false
    property bool done: false
    property bool ok: false
    property string resultMessage: ""
    // -1 = no percentage seen yet (indeterminate), 0..100 once git reports one.
    property int progressPercent: -1

    signal cloneSucceeded()

    function openFor(repoFullName) {
        repo = repoFullName
        cloning = false
        done = false
        ok = false
        resultMessage = ""
        progressPercent = -1
        progressArea.text = ""
        dirField.text = defaultDir()
        open()
    }

    function defaultDir() {
        return agCli.defaultCloneDir(repo)
    }

    title: qsTr("Clone Repository")
    modal: true
    width: Kirigami.Units.gridUnit * 28

    x: (parent.width - width) / 2
    y: (parent.height - implicitHeight) / 2

    onOpened: dirField.forceActiveFocus()

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        QQC2.Label {
            Layout.fillWidth: true
            text: qsTr("Clone %1").arg(dialog.repo)
            font.bold: true
            elide: Text.ElideMiddle
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.TextField {
                id: dirField
                Layout.fillWidth: true
                enabled: !dialog.cloning
                placeholderText: qsTr("Target directory")
            }
            QQC2.Button {
                text: qsTr("Browse…")
                enabled: !dialog.cloning
                onClicked: dirPicker.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.cloning
            spacing: Kirigami.Units.smallSpacing

            QQC2.ProgressBar {
                Layout.fillWidth: true
                indeterminate: dialog.progressPercent < 0
                value: dialog.progressPercent / 100
            }
            QQC2.Label {
                visible: dialog.progressPercent >= 0
                text: dialog.progressPercent + "%"
            }
        }

        QQC2.ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Kirigami.Units.gridUnit * 8
            visible: dialog.cloning || progressArea.text.length > 0

            QQC2.TextArea {
                id: progressArea
                readOnly: true
                font.family: "monospace"
                font.pointSize: Kirigami.Theme.smallFont.pointSize
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: dialog.done
            type: dialog.ok ? Kirigami.MessageType.Positive : Kirigami.MessageType.Error
            text: dialog.ok ? qsTr("Clone finished.") : qsTr("Clone failed: %1").arg(dialog.resultMessage)
        }
    }

    footer: QQC2.DialogButtonBox {
        QQC2.Button {
            text: qsTr("Clone")
            icon.name: "edit-clone"
            enabled: !dialog.cloning && dirField.text.trim().length > 0
            QQC2.DialogButtonBox.buttonRole: QQC2.DialogButtonBox.AcceptRole
            onClicked: {
                dialog.cloning = true
                dialog.done = false
                dialog.progressPercent = -1
                progressArea.text = ""
                agCli.cloneRepo(dialog.repo, dirField.text.trim())
            }
        }
        QQC2.Button {
            text: qsTr("Close")
            enabled: !dialog.cloning
            QQC2.DialogButtonBox.buttonRole: QQC2.DialogButtonBox.RejectRole
            onClicked: dialog.close()
        }
    }

    FileDialog {
        id: dirPicker
        title: qsTr("Choose directory")
        selectFolder: true
        onAccepted: dirField.text = Fmt.urlToPath(folder)
    }

    Connections {
        target: agCli
        function onCloneProgress(text) {
            // git reports per-stage percentages ("Receiving objects: 45%");
            // show the latest one as an approximate overall progress.
            var m = text.match(/(\d+)%/g)
            if (m)
                dialog.progressPercent = parseInt(m[m.length - 1])
            progressArea.append(text.replace(/\n+/g, "\n").trim())
        }
        function onCloneFinished(ok, message) {
            dialog.cloning = false
            dialog.done = true
            dialog.ok = ok
            dialog.resultMessage = message
            if (ok)
                dialog.cloneSucceeded()
        }
    }
}
