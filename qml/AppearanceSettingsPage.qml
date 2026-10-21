import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.ScrollablePage {
    id: page

    title: qsTr("Appearance")

    function choose(code) {
        var error = settings.saveAppearance(code)
        if (error.length > 0)
            page.showPassiveNotification(error, "long")
    }

    Kirigami.FormLayout {
        QQC2.RadioButton {
            Kirigami.FormData.label: qsTr("Color scheme:")
            text: qsTr("Light")
            checked: settings.appearance === "light"
            onToggled: if (checked) page.choose("light")
        }

        QQC2.RadioButton {
            text: qsTr("Dark")
            checked: settings.appearance === "dark"
            onToggled: if (checked) page.choose("dark")
        }

        QQC2.RadioButton {
            text: qsTr("Follow the system theme")
            checked: settings.appearance === "system"
            onToggled: if (checked) page.choose("system")
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 30
            wrapMode: Text.WordWrap
            opacity: 0.6
            text: qsTr("Applied immediately and remembered for the next start. The system theme option keeps following the desktop.")
        }
    }
}
