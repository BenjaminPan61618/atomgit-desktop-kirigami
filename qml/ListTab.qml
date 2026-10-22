import QtQuick 2.15
import QtQuick.Controls 2.15 as QQC2
import QtQuick.Layouts 1.15
import org.kde.kirigami 2.15 as Kirigami
import "Format.js" as Fmt

// Generic list tab used by RepoDetailPage for PRs / Issues / Commits /
// Branches / Releases. Data arrives via setItems() from the page's
// AgCliBridge signal handlers; loading is triggered lazily by ensureLoaded().
Item {
    id: root

    property string opKey: ""
    property var stateOptions: []
    property string emptyText: qsTr("Nothing here yet.")
    property string baseUrl: ""
    property bool loaded: false
    property bool loading: false
    property string errorText: ""

    signal requestLoad(string state)

    function ensureLoaded() {
        if (!loaded && !loading)
            reload()
    }

    function reload() {
        loading = true
        errorText = ""
        requestLoad(stateOptions.length > 0 ? stateOptions[stateCombo.currentIndex] : "")
    }

    function setItems(items) {
        listModel.clear()
        for (var i = 0; i < items.length; i++)
            listModel.append(items[i])
        loading = false
        loaded = true
        errorText = ""
    }

    ListModel { id: listModel }

    Connections {
        target: agCli
        function onErrorOccurred(op, message) {
            if (op === root.opKey) {
                root.loading = false
                root.errorText = message
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            visible: root.stateOptions.length > 0
            spacing: Kirigami.Units.smallSpacing

            QQC2.ComboBox {
                id: stateCombo
                Layout.preferredWidth: Kirigami.Units.gridUnit * 8
                model: root.stateOptions
                onCurrentIndexChanged: {
                    if (root.loaded)
                        root.reload()
                }
            }
            Item { Layout.fillWidth: true }
            QQC2.ToolButton {
                icon.name: "view-refresh"
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.text: qsTr("Refresh")
                onClicked: root.reload()
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: root.errorText.length > 0
            type: Kirigami.MessageType.Error
            text: root.errorText
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: root.loading
            visible: running
        }

        QQC2.Label {
            Layout.alignment: Qt.AlignHCenter
            visible: root.loaded && listModel.count === 0 && !root.loading && root.errorText.length === 0
            opacity: 0.6
            text: root.emptyText
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: listModel
            spacing: Kirigami.Units.smallSpacing

            delegate: QQC2.ItemDelegate {
                width: ListView.view.width
                // The vertical scrollbar overlays the right edge of the list;
                // reserve room so the trailing state label stays readable.
                rightPadding: Kirigami.Units.gridUnit * 2
                property string itemUrl: model.url || root.baseUrl || ""

                contentItem: ColumnLayout {
                    spacing: 2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        QQC2.Label {
                            visible: text.length > 0
                            text: model.number ? "#" + model.number : ""
                            font.bold: true
                            opacity: 0.7
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: model.title || model.name || model.tag || (model.sha ? String(model.sha).substring(0, 10) : "") || model.subject || ""
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            visible: model.default === true
                            text: "default"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.highlightColor
                        }
                        QQC2.Label {
                            visible: model.draft === true
                            text: "draft"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.neutralTextColor
                        }
                        QQC2.Label {
                            visible: model.prerelease === true
                            text: "prerelease"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.neutralTextColor
                        }
                        QQC2.Label {
                            visible: text.length > 0
                            text: model.state || ""
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: model.state === "open" ? Kirigami.Theme.positiveTextColor
                                                          : Kirigami.Theme.neutralTextColor
                        }
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                        opacity: 0.7
                        text: {
                            var parts = []
                            if (model.author)
                                parts.push(model.author)
                            if (model.creator)
                                parts.push(model.creator)
                            var d = model.createdAt || model.date || model.updatedAt || ""
                            if (d)
                                parts.push(Fmt.date(d))
                            return parts.join(" · ")
                        }
                    }
                }

                onClicked: {
                    if (itemUrl.length > 0)
                        agCli.browse(itemUrl)
                }
            }

            QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
        }
    }
}
