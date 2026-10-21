import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami

Kirigami.ScrollablePage {
    id: page

    title: qsTr("Language")

    Kirigami.FormLayout {
        QQC2.RadioButton {
            Kirigami.FormData.label: qsTr("Language:")
            text: qsTr("Follow the system language (%1)").arg(Qt.locale().nativeLanguageName)
            checked: settings.language === "system"
            onToggled: if (checked) settings.setLanguage("system")
        }

        QQC2.RadioButton {
            text: qsTr("English")
            checked: settings.language === "en"
            onToggled: if (checked) settings.setLanguage("en")
        }

        QQC2.RadioButton {
            text: qsTr("Simplified Chinese")
            checked: settings.language === "zh_CN"
            onToggled: if (checked) settings.setLanguage("zh_CN")
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 30
            wrapMode: Text.WordWrap
            opacity: 0.6
            text: qsTr("The interface switches immediately and the choice is remembered for the next start.")
        }
    }
}
