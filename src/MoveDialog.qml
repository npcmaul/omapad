import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Dialog {
    id: dialog

    property bool darkMode: true
    property color pageColor: "#141414"
    property color panelColor: "#1e1e1e"
    property color textColor: "#e6e6e6"
    property color mutedColor: "#909191"
    property color activeButtonColor: "#ffd60a"
    property color activeButtonLabelColor: "#141414"
    property real textScale: 1.0
    property int themeRadius: 0
    property real containerWidth: 800
    property real containerHeight: 600

    property string entryName: ""
    property string currentParentPath: ""
    property var folders: []

    signal folderChosen(string targetDir)

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: Math.min(Math.round(400 * textScale), Math.max(280, containerWidth - 48))
    x: Math.round((containerWidth - width) / 2)
    y: Math.round((containerHeight - height) / 2)
    padding: Math.round(20 * textScale)

    background: Rectangle {
        color: dialog.pageColor
        border.color: Qt.rgba(dialog.textColor.r, dialog.textColor.g, dialog.textColor.b, 0.22)
        border.width: 1
        radius: dialog.themeRadius
    }

    contentItem: ColumnLayout {
        spacing: Math.round(12 * dialog.textScale)

        Label {
            Layout.fillWidth: true
            text: qsTr("Move \"%1\" to folder").arg(dialog.entryName)
            color: dialog.textColor
            font.family: "IBM Plex Mono"
            font.pixelSize: Math.round(14 * dialog.textScale)
            font.weight: Font.Medium
            elide: Text.ElideRight
        }

        ListView {
            id: folderList
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(Math.round(240 * dialog.textScale),
                                             Math.max(Math.round(72 * dialog.textScale), contentHeight))
            clip: true
            model: dialog.folders
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: ItemDelegate {
                required property var modelData
                width: folderList.width
                height: Math.round(32 * dialog.textScale)
                highlighted: modelData.path === dialog.currentParentPath

                contentItem: Label {
                    text: modelData.label
                    color: highlighted ? dialog.activeButtonColor : dialog.textColor
                    font.family: "IBM Plex Mono"
                    font.pixelSize: Math.round(12 * dialog.textScale)
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideLeft
                }

                onClicked: {
                    dialog.folderChosen(modelData.path);
                    dialog.close();
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Cancel")
                flat: true
                onClicked: dialog.close()
            }
        }
    }
}
