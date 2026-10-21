import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import QtQuick.Dialogs 1.3
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

Kirigami.ScrollablePage {
    id: page

    title: qsTr("Clone")

    Kirigami.FormLayout {
        RowLayout {
            Kirigami.FormData.label: qsTr("Default directory:")

            QQC2.TextField {
                id: dirField
                Layout.preferredWidth: Kirigami.Units.gridUnit * 18
                placeholderText: qsTr("~/git (default)")
                text: settings.cloneDirectory
            }

            QQC2.Button {
                text: qsTr("Browse…")
                onClicked: dirPicker.open()
            }
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 30
            wrapMode: Text.WordWrap
            opacity: 0.6
            text: qsTr("Pre-filled as the target directory of new clones. Leave the field empty to keep ~/git.")
        }

        QQC2.Button {
            text: qsTr("Apply")
            icon.name: "dialog-ok-apply"
            onClicked: {
                var error = settings.saveCloneDirectory(dirField.text)
                if (error.length > 0) {
                    page.showPassiveNotification(error, "long")
                } else {
                    dirField.text = settings.cloneDirectory
                    page.showPassiveNotification(qsTr("Clone settings saved."))
                }
            }
        }
    }

    FileDialog {
        id: dirPicker
        title: qsTr("Choose clone directory")
        selectFolder: true
        folder: shortcuts.home
        onAccepted: dirField.text = Fmt.urlToPath(folder)
    }
}
