import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: sidebar

    property var browser
    property string activeFilePath: ""
    property bool darkMode: true
    property color panelColor: "#1e1e1e"
    property color textColor: "#e6e6e6"
    property color mutedColor: "#909191"
    property color accentColor: "#f5b82e"
    property color accentForeground: "#141414"
    property real textScale: 1.0
    property int themeRadius: 0
    property bool overlayMode: false
    readonly property bool resizing: resizeHandle.pressed

    readonly property color dividerColor: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.12 : 0.10)
    readonly property color hoverColor: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.06 : 0.05)
    readonly property color pressColor: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.12 : 0.09)
    readonly property color activeRowFill: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.10 : 0.08)
    readonly property color searchFill: Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.04 : 0.03)
    readonly property color searchBorder: searchInput.activeFocus
                                          ? accentColor
                                          : Qt.rgba(textColor.r, textColor.g, textColor.b, darkMode ? 0.14 : 0.12)

    readonly property int scaled13: Math.max(1, Math.round(13 * textScale))
    readonly property int scaled12: Math.max(1, Math.round(12 * textScale))
    readonly property int scaled11: Math.max(1, Math.round(11 * textScale))
    readonly property int rowRadius: themeRadius > 0 ? Math.min(6, themeRadius) : 6
    readonly property int noteRowHeight: Math.max(46, Math.round(52 * textScale))
    readonly property int headerRowHeight: Math.max(28, Math.round(32 * textScale))

    signal toggleSidebarRequested()
    signal fileSelected(string path)
    signal newNoteRequested()
    signal newNoteInFolderRequested(string folderPath)
    signal renameRequested(string path, string currentName)
    signal deleteRequested(string path)
    signal closeSearchRequested()

    function focusSearch() {
        searchInput.forceActiveFocus();
        searchInput.selectAll();
    }

    function openFirstHit() {
        if (!browser)
            return;
        const rows = browser.noteListItems;
        for (let i = 0; i < rows.length; ++i) {
            if (!rows[i].isHeader && rows[i].path) {
                sidebar.fileSelected(rows[i].path);
                return;
            }
        }
    }

    color: panelColor
    clip: true

    // Right border divider (highlights with accent color when hovering/dragging resize handle)
    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: (resizeHover.hovered || resizeHandle.pressed) ? 2 : 1
        color: (resizeHover.hovered || resizeHandle.pressed)
               ? sidebar.accentColor
               : sidebar.dividerColor
        Behavior on color { ColorAnimation { duration: 100 } }
        z: 11
    }

    // 1:1 Wayland-safe resizable drag handle along the right edge
    MouseArea {
        id: resizeHandle
        objectName: "sidebarResizeHandle"
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 10
        z: 12
        visible: sidebar.browser !== null
        hoverEnabled: true
        cursorShape: Qt.SizeHorCursor
        property real startSceneX: 0
        property int startWidth: 260

        HoverHandler { id: resizeHover }

        onPressed: function(mouse) {
            const target = sidebar.parent ? sidebar.parent : sidebar;
            startSceneX = mapToItem(target, mouse.x, 0).x;
            startWidth = sidebar.width;
        }
        onPositionChanged: function(mouse) {
            if (!pressed || !sidebar.browser)
                return;
            const target = sidebar.parent ? sidebar.parent : sidebar;
            const currentX = mapToItem(target, mouse.x, 0).x;
            const delta = currentX - startSceneX;
            const mirrored = Qt.application.layoutDirection === Qt.RightToLeft;
            const scale = Math.max(0.5, sidebar.textScale);
            const rawWidth = Math.round((startWidth + (mirrored ? -delta : delta)) / scale);
            sidebar.browser.setSidebarWidth(rawWidth);
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.rightMargin: 1
        spacing: 0

        // Row 1: Hamburger toggle + Search input (exact Scratchpad top row)
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Math.round(12 * sidebar.textScale)
            Layout.leftMargin: 10
            Layout.rightMargin: 12
            spacing: 8

            Rectangle {
                id: collapseButton
                objectName: "sidebarCollapseButton"
                Layout.preferredWidth: Math.max(28, Math.round(28 * sidebar.textScale))
                Layout.preferredHeight: Math.max(28, Math.round(28 * sidebar.textScale))
                radius: sidebar.rowRadius
                color: collapseMouse.pressed
                       ? sidebar.pressColor
                       : (collapseHover.hovered ? sidebar.hoverColor : "transparent")
                scale: collapseMouse.pressed ? 0.94 : 1.0
                Behavior on color { ColorAnimation { duration: 100 } }
                Behavior on scale { NumberAnimation { duration: 80; easing.type: Easing.OutQuad } }
                HoverHandler { id: collapseHover }

                Canvas {
                    id: collapseCanvas
                    anchors.centerIn: parent
                    width: Math.round(14 * sidebar.textScale)
                    height: Math.round(12 * sidebar.textScale)
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.clearRect(0, 0, width, height);
                        ctx.strokeStyle = collapseHover.hovered ? sidebar.textColor : sidebar.mutedColor;
                        ctx.lineWidth = Math.max(1.2, width / 11);
                        ctx.lineCap = "round";
                        const y1 = height * 0.2;
                        const y2 = height * 0.5;
                        const y3 = height * 0.8;
                        ctx.beginPath();
                        ctx.moveTo(1, y1); ctx.lineTo(width - 1, y1);
                        ctx.moveTo(1, y2); ctx.lineTo(width - 1, y2);
                        ctx.moveTo(1, y3); ctx.lineTo(width - 1, y3);
                        ctx.stroke();
                    }
                    Connections {
                        target: sidebar
                        function onTextColorChanged() { collapseCanvas.requestPaint(); }
                        function onMutedColorChanged() { collapseCanvas.requestPaint(); }
                    }
                    Connections {
                        target: collapseHover
                        function onHoveredChanged() { collapseCanvas.requestPaint(); }
                    }
                }

                MouseArea {
                    id: collapseMouse
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: sidebar.toggleSidebarRequested()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(30, Math.round(32 * sidebar.textScale))
                radius: sidebar.rowRadius
                color: sidebar.searchFill
                border.color: sidebar.searchBorder
                border.width: 1
                Behavior on border.color { ColorAnimation { duration: 120 } }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 9
                    anchors.rightMargin: 6
                    spacing: 7

                    Canvas {
                        id: searchIcon
                        Layout.preferredWidth: Math.round(13 * sidebar.textScale)
                        Layout.preferredHeight: Math.round(13 * sidebar.textScale)
                        onPaint: {
                            const ctx = getContext("2d");
                            ctx.clearRect(0, 0, width, height);
                            ctx.strokeStyle = sidebar.mutedColor;
                            ctx.lineWidth = Math.max(1.2, width / 10);
                            ctx.lineCap = "round";
                            const r = width * 0.34;
                            const cx = width * 0.42;
                            const cy = height * 0.42;
                            ctx.beginPath();
                            ctx.arc(cx, cy, r, 0, Math.PI * 2);
                            ctx.moveTo(cx + r * 0.72, cy + r * 0.72);
                            ctx.lineTo(width - 1.2, height - 1.2);
                            ctx.stroke();
                        }
                        Connections {
                            target: sidebar
                            function onMutedColorChanged() { searchIcon.requestPaint(); }
                        }
                    }

                    TextInput {
                        id: searchInput
                        objectName: "sidebarSearchInput"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: sidebar.textColor
                        selectionColor: sidebar.accentColor
                        selectedTextColor: sidebar.accentForeground
                        font.pixelSize: sidebar.scaled12
                        verticalAlignment: TextInput.AlignVCenter
                        clip: true
                        text: sidebar.browser ? sidebar.browser.searchQuery : ""
                        onTextChanged: {
                            if (sidebar.browser && sidebar.browser.searchQuery !== text)
                                sidebar.browser.setSearchQuery(text);
                        }
                        Keys.onReturnPressed: function(event) {
                            sidebar.openFirstHit();
                            event.accepted = true;
                        }
                        Keys.onEscapePressed: function(event) {
                            if (text.length > 0)
                                text = "";
                            sidebar.closeSearchRequested();
                            event.accepted = true;
                        }

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("Search")
                            visible: searchInput.text.length === 0
                            color: sidebar.mutedColor
                            font.pixelSize: sidebar.scaled12
                        }
                    }

                    Rectangle {
                        visible: searchInput.text.length > 0
                        Layout.preferredWidth: Math.round(18 * sidebar.textScale)
                        Layout.preferredHeight: Math.round(18 * sidebar.textScale)
                        radius: width / 2
                        color: clearHover.hovered ? sidebar.hoverColor : "transparent"
                        HoverHandler { id: clearHover }

                        Label {
                            anchors.centerIn: parent
                            text: "x"
                            color: sidebar.mutedColor
                            font.pixelSize: sidebar.scaled11
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                searchInput.text = "";
                                sidebar.closeSearchRequested();
                            }
                        }
                    }
                }
            }
        }

        // Row 2: Full-width "+ New Note" action (exact Scratchpad layout)
        Rectangle {
            id: newNoteButton
            objectName: "sidebarNewNoteButton"
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(34, Math.round(36 * sidebar.textScale))
            Layout.topMargin: Math.round(10 * sidebar.textScale)
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.bottomMargin: Math.round(6 * sidebar.textScale)
            radius: sidebar.rowRadius
            color: newNoteMouse.pressed
                   ? sidebar.pressColor
                   : (newNoteHover.hovered ? sidebar.hoverColor : "transparent")
            scale: newNoteMouse.pressed ? 0.98 : 1.0
            Behavior on color { ColorAnimation { duration: 100 } }
            Behavior on scale { NumberAnimation { duration: 80; easing.type: Easing.OutQuad } }
            HoverHandler { id: newNoteHover }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                spacing: 10

                Label {
                    text: "+"
                    color: sidebar.accentColor
                    font.pixelSize: Math.round(18 * sidebar.textScale)
                    font.weight: Font.Light
                    verticalAlignment: Text.AlignVCenter
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("New Note")
                    color: sidebar.textColor
                    font.pixelSize: sidebar.scaled12
                    font.weight: Font.Medium
                    verticalAlignment: Text.AlignVCenter
                }
            }

            MouseArea {
                id: newNoteMouse
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: sidebar.newNoteRequested()
            }
        }

        // Date-grouped notes list (Pinned, Today, Yesterday, Previous 7 Days, Previous 30 Days, Older)
        ListView {
            id: notesList
            objectName: "sidebarNotesList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            bottomMargin: 10
            model: sidebar.browser ? sidebar.browser.noteListItems : []
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Item {
                id: noteDelegate
                required property var modelData
                readonly property bool isHeader: modelData.isHeader === true
                readonly property bool isFolderHeader: modelData.isFolderHeader === true
                readonly property bool isActive: !isHeader
                                                 && sidebar.activeFilePath.length > 0
                                                 && modelData.path === sidebar.activeFilePath
                width: notesList.width
                height: isHeader ? sidebar.headerRowHeight : sidebar.noteRowHeight

                // Plain date/Pinned section header
                Label {
                    visible: noteDelegate.isHeader && !noteDelegate.isFolderHeader
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 16
                    anchors.bottomMargin: 5
                    text: noteDelegate.isHeader ? noteDelegate.modelData.label : ""
                    color: sidebar.mutedColor
                    opacity: 0.85
                    font.pixelSize: sidebar.scaled11
                    font.weight: Font.Medium
                }

                // Collapsible multi-root workspace folder header
                Rectangle {
                    visible: noteDelegate.isFolderHeader
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    anchors.topMargin: 2
                    radius: sidebar.rowRadius
                    color: folderHeaderHover.hovered || folderMenu.opened
                           ? sidebar.hoverColor : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }
                    HoverHandler { id: folderHeaderHover }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 6

                        Label {
                            text: (noteDelegate.isFolderHeader && noteDelegate.modelData.expanded) ? "v" : ">"
                            color: sidebar.mutedColor
                            font.pixelSize: sidebar.scaled11
                        }

                        Label {
                            Layout.fillWidth: true
                            text: noteDelegate.isFolderHeader ? noteDelegate.modelData.label : ""
                            color: sidebar.textColor
                            font.pixelSize: sidebar.scaled11
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        Label {
                            text: noteDelegate.isFolderHeader ? String(noteDelegate.modelData.count) : ""
                            color: sidebar.mutedColor
                            opacity: 0.7
                            font.pixelSize: sidebar.scaled11
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: function(mouse) {
                            if (!noteDelegate.isFolderHeader)
                                return;
                            if (mouse.button === Qt.RightButton) {
                                folderMenu.popup();
                                return;
                            }
                            sidebar.browser.toggleFolderSection(noteDelegate.modelData.folderPath);
                        }
                    }

                    Menu {
                        id: folderMenu
                        MenuItem {
                            text: qsTr("New Note Here")
                            onTriggered: sidebar.newNoteInFolderRequested(noteDelegate.modelData.folderPath)
                        }
                        MenuItem {
                            text: qsTr("Show in folder")
                            onTriggered: sidebar.browser.revealInFileManager(noteDelegate.modelData.folderPath)
                        }
                        MenuItem {
                            text: qsTr("Remove from Workspace")
                            onTriggered: sidebar.browser.removeWorkspaceFolder(noteDelegate.modelData.folderPath)
                        }
                    }
                }

                // Clean Scratchpad note row (Title + Timestamp, no clutter)
                Rectangle {
                    visible: !noteDelegate.isHeader
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    anchors.topMargin: 1
                    anchors.bottomMargin: 1
                    radius: sidebar.rowRadius
                    color: noteDelegate.isActive
                           ? sidebar.activeRowFill
                           : (noteMouse.pressed
                              ? sidebar.pressColor
                              : (noteHover.hovered || noteMenu.opened ? sidebar.hoverColor : "transparent"))
                    scale: noteMouse.pressed ? 0.985 : 1.0
                    Behavior on color { ColorAnimation { duration: 100 } }
                    Behavior on scale { NumberAnimation { duration: 80; easing.type: Easing.OutQuad } }
                    HoverHandler { id: noteHover }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        anchors.topMargin: 6
                        anchors.bottomMargin: 6
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 5

                            Label {
                                visible: !noteDelegate.isHeader && noteDelegate.modelData.pinned === true
                                text: "*"
                                color: sidebar.accentColor
                                font.pixelSize: sidebar.scaled12
                                font.weight: Font.Bold
                            }

                            Label {
                                Layout.fillWidth: true
                                text: noteDelegate.isHeader ? "" : noteDelegate.modelData.title
                                color: sidebar.textColor
                                font.pixelSize: sidebar.scaled12
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            text: noteDelegate.isHeader ? "" : noteDelegate.modelData.subtitle
                            color: sidebar.mutedColor
                            font.pixelSize: sidebar.scaled11
                            elide: Text.ElideRight
                        }
                    }

                    MouseArea {
                        id: noteMouse
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: function(mouse) {
                            if (noteDelegate.isHeader)
                                return;
                            if (mouse.button === Qt.RightButton) {
                                noteMenu.popup();
                                return;
                            }
                            sidebar.fileSelected(noteDelegate.modelData.path);
                        }
                    }

                    Menu {
                        id: noteMenu

                        MenuItem {
                            text: (!noteDelegate.isHeader && noteDelegate.modelData.pinned)
                                  ? qsTr("Unpin") : qsTr("Pin")
                            onTriggered: sidebar.browser.togglePin(noteDelegate.modelData.path)
                        }
                        MenuItem {
                            text: qsTr("Rename")
                            onTriggered: sidebar.renameRequested(noteDelegate.modelData.path,
                                                                 noteDelegate.modelData.name)
                        }
                        MenuItem {
                            text: qsTr("Show in folder")
                            onTriggered: sidebar.browser.revealInFileManager(noteDelegate.modelData.path)
                        }
                        MenuItem {
                            text: qsTr("Delete")
                            onTriggered: sidebar.deleteRequested(noteDelegate.modelData.path)
                        }
                    }
                }
            }
        }
    }
}
