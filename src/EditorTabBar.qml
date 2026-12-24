import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: tabBar

    property var tabs: []
    property string activePath: ""
    property bool previewMode: false
    property bool darkMode: true
    property color pageColor: "#141414"
    property color panelColor: "#1e1e1e"
    property color textColor: "#e6e6e6"
    property color mutedColor: "#909191"
    property color accentColor: "#f5b82e"
    property real textScale: 1.0
    property int themeRadius: 0

    readonly property color dividerColor: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.12 : 0.10)
    readonly property color hoverColor: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.06 : 0.05)

    signal tabSelected(string path)
    signal tabClosed(string path)
    signal previewToggled()

    color: panelColor
    height: Math.max(30, Math.round(32 * textScale))
    visible: true
    clip: true

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: tabBar.dividerColor
        z: 3
    }

    ListView {
        id: tabList
        objectName: "editorTabList"
        anchors.left: parent.left
        anchors.right: previewToggle.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        orientation: ListView.Horizontal
        clip: true
        spacing: 0
        model: tabBar.tabs
        boundsBehavior: Flickable.StopAtBounds

        delegate: Rectangle {
            id: tabItem
            objectName: "editorTabItem"
            required property var modelData
            readonly property bool isActive: modelData.path === tabBar.activePath

            width: Math.max(Math.round(110 * tabBar.textScale),
                            Math.min(Math.round(220 * tabBar.textScale),
                                     tabLabel.implicitWidth + Math.round(44 * tabBar.textScale)))
            height: tabList.height
            color: isActive
                   ? tabBar.pageColor
                   : (tabHover.hovered ? tabBar.hoverColor : "transparent")
            Behavior on color { ColorAnimation { duration: 100 } }

            HoverHandler { id: tabHover }

            // Right hairline divider between tabs
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: tabBar.dividerColor
            }

            // Crisp active bottom accent bar
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 2
                visible: tabItem.isActive
                color: tabBar.accentColor
                z: 4
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                cursorShape: Qt.PointingHandCursor
                onClicked: function(mouse) {
                    if (mouse.button === Qt.MiddleButton)
                        tabBar.tabClosed(tabItem.modelData.path);
                    else
                        tabBar.tabSelected(tabItem.modelData.path);
                }
            }

            Label {
                id: tabLabel
                anchors.left: parent.left
                anchors.right: closeBtn.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 12
                anchors.rightMargin: 4
                text: tabItem.modelData.title
                color: tabItem.isActive ? tabBar.textColor : tabBar.mutedColor
                font.pixelSize: Math.max(1, Math.round(12 * tabBar.textScale))
                font.weight: tabItem.isActive ? Font.Medium : Font.Normal
                elide: Text.ElideRight
            }

            Rectangle {
                id: closeBtn
                objectName: "editorTabCloseButton"
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(18, Math.round(18 * tabBar.textScale))
                height: Math.max(18, Math.round(18 * tabBar.textScale))
                radius: tabBar.themeRadius > 0 ? Math.min(4, tabBar.themeRadius) : 4
                opacity: (tabItem.isActive || tabHover.hovered) ? 1.0 : 0.0
                enabled: opacity > 0.1
                color: closeHover.hovered
                       ? Qt.rgba(tabBar.textColor.r, tabBar.textColor.g, tabBar.textColor.b, 0.14)
                       : "transparent"
                Behavior on opacity { NumberAnimation { duration: 100 } }
                Behavior on color { ColorAnimation { duration: 90 } }

                HoverHandler { id: closeHover }

                Label {
                    anchors.centerIn: parent
                    text: "x"
                    color: closeHover.hovered ? tabBar.textColor : tabBar.mutedColor
                    font.pixelSize: Math.max(1, Math.round(11 * tabBar.textScale))
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: tabBar.tabClosed(tabItem.modelData.path)
                }
            }
        }
    }

    Rectangle {
        id: previewToggle
        objectName: "previewModeToggle"
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        width: previewToggleLabel.implicitWidth + Math.round(18 * tabBar.textScale)
        height: Math.max(22, Math.round(22 * tabBar.textScale))
        radius: tabBar.themeRadius > 0 ? Math.min(4, tabBar.themeRadius) : 4
        color: tabBar.previewMode
               ? Qt.rgba(tabBar.accentColor.r, tabBar.accentColor.g, tabBar.accentColor.b, 0.20)
               : (previewToggleHover.hovered ? tabBar.hoverColor : "transparent")
        border.color: tabBar.previewMode ? tabBar.accentColor : tabBar.dividerColor
        border.width: 1
        Behavior on color { ColorAnimation { duration: 100 } }
        Behavior on border.color { ColorAnimation { duration: 100 } }
        HoverHandler { id: previewToggleHover }

        Label {
            id: previewToggleLabel
            anchors.centerIn: parent
            text: tabBar.previewMode ? qsTr("Edit") : qsTr("Preview")
            color: tabBar.previewMode ? tabBar.textColor : tabBar.mutedColor
            font.pixelSize: Math.max(1, Math.round(11 * tabBar.textScale))
            font.weight: tabBar.previewMode ? Font.Medium : Font.Normal
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: tabBar.previewToggled()
        }
    }
}
