import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Dialog {
    id: dialog

    property bool darkMode: true
    property color pageColor: "#141414"
    property color textColor: "#e6e6e6"
    property color mutedColor: "#909191"
    property color activeButtonColor: "#ffd60a"
    property color activeButtonLabelColor: "#141414"
    property real textScale: 1.0
    property int themeRadius: 0
    property real containerWidth: 800
    property real containerHeight: 600

    property string heading: ""
    property string placeholder: ""
    property string confirmLabel: qsTr("OK")
    property string initialValue: ""
    property string errorText: ""

    signal acceptedWithText(string value)

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    width: Math.min(Math.round(380 * textScale), Math.max(260, containerWidth - 48))
    x: Math.round((containerWidth - width) / 2)
    y: Math.round((containerHeight - height) / 2)
    padding: Math.round(20 * textScale)

    background: Rectangle {
        color: dialog.pageColor
        border.color: Qt.rgba(dialog.textColor.r, dialog.textColor.g, dialog.textColor.b, 0.22)
        border.width: 1
        radius: dialog.themeRadius
    }

    onAboutToShow: {
        errorText = "";
        nameInput.text = initialValue;
        nameInput.forceActiveFocus();
        nameInput.selectAll();
    }

    contentItem: ColumnLayout {
        spacing: Math.round(12 * dialog.textScale)

        Label {
            Layout.fillWidth: true
            text: dialog.heading
            color: dialog.textColor
            font.family: "IBM Plex Mono"
            font.pixelSize: Math.round(15 * dialog.textScale)
            font.weight: Font.Medium
            elide: Text.ElideRight
        }

        TextField {
            id: nameInput
            objectName: "nameDialogInput"
            Layout.fillWidth: true
            placeholderText: dialog.placeholder
            color: dialog.textColor
            font.family: "IBM Plex Mono"
            font.pixelSize: Math.round(13 * dialog.textScale)
            selectByMouse: true
            onAccepted: {
                if (text.trim().length > 0)
                    dialog.acceptedWithText(text.trim());
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dialog.errorText.length > 0
            text: dialog.errorText
            color: "#e06c75"
            font.family: "IBM Plex Mono"
            font.pixelSize: Math.round(11 * dialog.textScale)
            wrapMode: Text.WordWrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Math.round(4 * dialog.textScale)
            spacing: Math.round(8 * dialog.textScale)

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("Cancel")
                flat: true
                onClicked: dialog.close()
            }

            Button {
                text: dialog.confirmLabel
                highlighted: true
                enabled: nameInput.text.trim().length > 0
                Material.background: dialog.activeButtonColor
                Material.foreground: dialog.activeButtonLabelColor
                onClicked: dialog.acceptedWithText(nameInput.text.trim())
            }
        }
    }
}
