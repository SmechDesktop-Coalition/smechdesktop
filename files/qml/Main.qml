// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import SmechUI

QQC2.ApplicationWindow {
    id: win

    width: 980
    height: 640
    minimumWidth: 640
    minimumHeight: 400
    visible: true
    title: files.title
    color: Kirigami.Theme.backgroundColor

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    property bool listView: false
    property bool editingPath: false
    property string error: ""
    property bool showPreview: false
    property var tabs: [files.saveState()]
    property int tab: 0
    property var preview: ({})

    function refreshPreview() { preview = showPreview ? files.preview() : ({}) }
    onShowPreviewChanged: refreshPreview()

    function storeTab() {
        var all = tabs.slice()
        all[tab] = files.saveState()
        tabs = all
    }
    function switchTab(n) {
        if (n === tab || n < 0 || n >= tabs.length) return
        storeTab()
        tab = n
        files.restoreState(tabs[n])
    }
    function newTab(url) {
        storeTab()
        var all = tabs.slice()
        all.push({ url: url, back: [], forward: [] })
        tabs = all
        tab = all.length - 1
        files.restoreState(all[tab])
    }
    function closeTab(n) {
        if (tabs.length < 2) return
        storeTab()
        var all = tabs.slice()
        all.splice(n, 1)
        var next = n < tab || tab >= all.length ? Math.max(0, tab - 1) : tab
        tabs = all
        tab = next
        files.restoreState(all[next])
    }
    function dropOn(drop, url) {
        if (!drop.hasUrls) return
        files.drop(drop.urls, url)
        drop.accept()
    }
    readonly property var view: listView ? list : grid
    readonly property bool hasSelection: files.selectionCount > 0

    function dialogOpen() { return nameDialog.visible || confirmDialog.visible }
    function askName(title, initial, action) {
        nameDialog.title = title
        nameDialog.action = action
        nameField.text = initial
        nameDialog.open()
    }
    function confirm(title, text, action) {
        confirmDialog.title = title
        confirmText.text = text
        confirmDialog.action = action
        confirmDialog.open()
    }
    function startRename() {
        var row = files.firstSelected()
        if (row < 0 || files.inTrash) return
        if (files.selectionCount > 1) {
            askName(qsTr("Rename %1 files (# is the number)").arg(files.selectionCount), qsTr("File #"), name => files.batchRename(name))
            return
        }
        askName(qsTr("Rename"), files.nameAt(row), name => files.rename(row, name))
    }
    function removeSelection(permanently) {
        if (!hasSelection) return
        if (!permanently && !files.inTrash) { files.trash(); return }
        var what = files.selectionCount === 1 ? files.nameAt(files.firstSelected()) : qsTr("%1 items").arg(files.selectionCount)
        confirm(qsTr("Delete permanently?"), qsTr("%1 will be deleted. This cannot be undone.").arg(what), () => files.deletePermanently())
    }
    function moveCurrent(step, modifiers) {
        if (files.count === 0) return
        var from = view.currentIndex < 0 || !hasSelection ? -1 : view.currentIndex
        var to = from < 0 ? 0 : Math.max(0, Math.min(files.count - 1, from + step))
        view.currentIndex = to
        files.select(to, false, modifiers & Qt.ShiftModifier)
        view.positionViewAtIndex(to, listView ? ListView.Contain : GridView.Contain)
    }

    Connections {
        target: files
        function onFailed(message) { win.error = message; errorTimer.restart() }
        function onLocationChanged() { win.editingPath = false; win.view.forceActiveFocus(); win.storeTab() }
        function onSelectionChanged() { win.refreshPreview() }
        function onContentChanged() { win.refreshPreview() }
    }
    Timer { id: errorTimer; interval: 6000; onTriggered: win.error = "" }

    Shortcut { sequence: "Alt+Left"; onActivated: files.back() }
    Shortcut { sequence: "Alt+Right"; onActivated: files.forward() }
    Shortcut { sequence: "Alt+Up"; onActivated: files.up() }
    Shortcut { sequence: "F5"; onActivated: files.reload() }
    Shortcut { sequence: "Ctrl+H"; onActivated: files.showHidden = !files.showHidden }
    Shortcut { sequence: "Ctrl+L"; onActivated: win.editingPath = true }
    Shortcut { sequence: "Ctrl+F"; onActivated: filterField.forceActiveFocus() }
    Shortcut { sequence: "Ctrl+T"; onActivated: win.newTab(files.url) }
    Shortcut { sequence: "Ctrl+W"; onActivated: win.tabs.length > 1 ? win.closeTab(win.tab) : win.close() }
    Shortcut { sequence: "Ctrl+Tab"; onActivated: win.switchTab((win.tab + 1) % win.tabs.length) }
    Shortcut { sequence: "Ctrl+P"; onActivated: win.showPreview = !win.showPreview }
    Shortcut { sequence: "Alt+Return"; onActivated: files.properties() }
    Shortcut { sequence: "Ctrl+1"; onActivated: win.listView = false }
    Shortcut { sequence: "Ctrl+2"; onActivated: win.listView = true }
    Shortcut { sequence: "Ctrl+Shift+N"; onActivated: win.askName(qsTr("New folder"), qsTr("New folder"), name => files.newFolder(name)) }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ---------------------------------------------------------------- places
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 200
            color: Qt.darker(Kirigami.Theme.backgroundColor, 1.18)

            ListView {
                id: places
                anchors.fill: parent
                anchors.margins: 8
                clip: true
                model: files.places
                delegate: Column {
                    id: place
                    required property var modelData
                    required property int index
                    readonly property bool active: files.url.toString() === modelData.url.toString()
                    readonly property bool first: index === 0 || places.model[index - 1].group !== modelData.group
                    width: ListView.view.width
                    SSectionLabel {
                        visible: place.first
                        title: place.modelData.group
                        leftPadding: 8
                        topPadding: 8
                        bottomPadding: 6
                    }
                    SHighlight {
                        width: parent.width
                        height: 32
                        selected: place.active
                        hovered: placeMouse.containsMouse
                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            x: 8
                            spacing: 10
                            Kirigami.Icon { width: 18; height: 18; source: place.modelData.icon }
                            QQC2.Label { text: place.modelData.name; width: place.width - 44; elide: Text.ElideRight }
                        }
                        DropArea { anchors.fill: parent; onDropped: drop => win.dropOn(drop, place.modelData.url) }
                        MouseArea {
                            id: placeMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: event => {
                                if (event.button === Qt.RightButton) {
                                    if (!place.modelData.bookmark && !place.modelData.eject) return
                                    placeMenu.place = place.modelData
                                    placeMenu.popup()
                                } else if (place.modelData.unmounted) files.mountPlace(place.modelData.row)
                                else files.openUrl(place.modelData.url)
                            }
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ------------------------------------------------------------ toolbar
            RowLayout {
                Layout.fillWidth: true
                Layout.margins: 6
                spacing: 2

                SToolButton { iconName: "go-previous"; tip: qsTr("Back"); enabled: files.canBack; onClicked: files.back() }
                SToolButton { iconName: "go-next"; tip: qsTr("Forward"); enabled: files.canForward; onClicked: files.forward() }
                SToolButton { iconName: "go-up"; tip: qsTr("Up"); enabled: files.canUp; onClicked: files.up() }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.leftMargin: 6
                    Layout.rightMargin: 6
                    Layout.preferredHeight: 34
                    color: Qt.alpha(Kirigami.Theme.textColor, 0.06)
                    clip: true

                    MouseArea { anchors.fill: parent; onClicked: win.editingPath = true }
                    Row {
                        visible: !win.editingPath
                        anchors.verticalCenter: parent.verticalCenter
                        x: Math.min(4, parent.width - width - 4) // the current folder stays in sight
                        Repeater {
                            model: files.crumbs
                            Row {
                                id: crumb
                                required property var modelData
                                required property int index
                                QQC2.Label {
                                    visible: crumb.index > 0
                                    text: "\u203a"
                                    opacity: 0.5
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                                QQC2.ToolButton {
                                    text: crumb.modelData.name
                                    focusPolicy: Qt.NoFocus
                                    onClicked: files.openUrl(crumb.modelData.url)
                                }
                            }
                        }
                    }
                    QQC2.TextField {
                        visible: win.editingPath
                        anchors.fill: parent
                        onVisibleChanged: if (visible) { text = files.location; forceActiveFocus(); selectAll() }
                        onAccepted: { var typed = text; win.editingPath = false; files.openInput(typed); win.view.forceActiveFocus() }
                        Keys.onEscapePressed: { win.editingPath = false; win.view.forceActiveFocus() }
                    }
                }

                QQC2.TextField {
                    id: filterField
                    Layout.preferredWidth: 170
                    placeholderText: qsTr("Filter, Enter to search")
                    text: files.filter
                    onTextEdited: { files.endSearch(); files.filter = text }
                    Keys.onEscapePressed: { files.endSearch(); files.filter = ""; win.view.forceActiveFocus() }
                    Keys.onReturnPressed: { if (text !== "") files.search(text); win.view.forceActiveFocus() }
                }
                SToolButton { iconName: "view-list-icons"; tip: qsTr("Icons"); checked: !win.listView; onClicked: win.listView = false }
                SToolButton { iconName: "view-list-details"; tip: qsTr("List"); checked: win.listView; onClicked: win.listView = true }
                SToolButton { iconName: "view-preview"; tip: qsTr("Preview (Ctrl+P)"); checked: win.showPreview; onClicked: win.showPreview = !win.showPreview }
                SToolButton { iconName: "view-hidden"; tip: qsTr("Hidden files"); checked: files.showHidden; onClicked: files.showHidden = !files.showHidden }
                SToolButton { iconName: "folder-new"; tip: qsTr("New folder"); enabled: !files.inTrash; onClicked: win.askName(qsTr("New folder"), qsTr("New folder"), name => files.newFolder(name)) }
                SToolButton { iconName: "trash-empty"; tip: qsTr("Empty Trash"); visible: files.inTrash; enabled: files.count > 0
                    onClicked: win.confirm(qsTr("Empty the Trash?"), qsTr("Everything in the Trash will be deleted. This cannot be undone."), () => files.emptyTrash()) }
            }

            // ------------------------------------------------------------ tabs
            Row {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                spacing: 4
                visible: win.tabs.length > 1
                Repeater {
                    model: win.tabs.length
                    SHighlight {
                        id: tabItem
                        required property int index
                        width: 160
                        height: 28
                        selected: index === win.tab
                        hovered: tabMouse.containsMouse
                        QQC2.Label {
                            anchors { verticalCenter: parent.verticalCenter; left: parent.left; right: parent.right; leftMargin: 10; rightMargin: 28 }
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            text: tabItem.index === win.tab ? files.title : files.nameOf(win.tabs[tabItem.index].url)
                        }
                        MouseArea {
                            id: tabMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                            onClicked: event => event.button === Qt.MiddleButton ? win.closeTab(tabItem.index) : win.switchTab(tabItem.index)
                        }
                        SToolButton {
                            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                            height: 22; width: 22
                            iconName: "window-close"
                            tip: qsTr("Close tab")
                            onClicked: win.closeTab(tabItem.index)
                        }
                    }
                }
            }

            RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // ------------------------------------------------------------ files
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                FocusScope {
                    id: area
                    anchors.fill: parent
                    focus: true

                    Keys.onPressed: event => {
                        var ctrl = event.modifiers & Qt.ControlModifier
                        var shift = event.modifiers & Qt.ShiftModifier
                        var across = win.listView ? 1 : Math.max(1, Math.floor(grid.width / grid.cellWidth))
                        if (ctrl && event.key === Qt.Key_C) files.copy()
                        else if (ctrl && event.key === Qt.Key_X) files.cut()
                        else if (ctrl && event.key === Qt.Key_V) files.paste()
                        else if (ctrl && event.key === Qt.Key_A) files.selectAll()
                        else if (ctrl && event.key === Qt.Key_Z) files.undo()
                        else if (event.key === Qt.Key_Delete) win.removeSelection(shift)
                        else if (event.key === Qt.Key_F2) win.startRename()
                        else if (event.key === Qt.Key_Backspace) files.up()
                        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) files.activateSelection()
                        else if (event.key === Qt.Key_Escape) {
                            if (files.searching !== "") { files.endSearch(); filterField.text = ""; files.filter = "" }
                            else files.clearSelection()
                        }
                        else if (event.key === Qt.Key_Down) win.moveCurrent(across, event.modifiers)
                        else if (event.key === Qt.Key_Up) win.moveCurrent(-across, event.modifiers)
                        else if (event.key === Qt.Key_Right && !win.listView) win.moveCurrent(1, event.modifiers)
                        else if (event.key === Qt.Key_Left && !win.listView) win.moveCurrent(-1, event.modifiers)
                        else return
                        event.accepted = true
                    }

                    DropArea {
                        anchors.fill: parent
                        onDropped: drop => { if (!files.inTrash && files.searching === "") win.dropOn(drop, files.url) }
                    }

                    // The empty part of the folder: clear the selection, or offer the folder's menu.
                    MouseArea {
                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.BackButton | Qt.ForwardButton
                        onPressed: event => {
                            area.forceActiveFocus()
                            if (event.button === Qt.BackButton) files.back()
                            else if (event.button === Qt.ForwardButton) files.forward()
                            else {
                                files.clearSelection()
                                if (event.button === Qt.RightButton) folderMenu.popup()
                            }
                        }
                    }

                    GridView {
                        id: grid
                        anchors.fill: parent
                        anchors.margins: 8
                        visible: !win.listView
                        focus: !win.listView
                        clip: true
                        interactive: contentHeight > height
                        boundsBehavior: Flickable.StopAtBounds
                        cellWidth: 108
                        cellHeight: 112
                        model: files
                        keyNavigationEnabled: false
                        currentIndex: -1
                        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
                        property real kept: 0
                        Connections {
                            target: files
                            function onModelAboutToBeReset() { grid.kept = grid.contentY - grid.originY }
                            function onModelReset() { grid.forceLayout(); grid.contentY = grid.originY + Math.max(0, Math.min(grid.kept, grid.contentHeight - grid.height)) }
                        }

                        delegate: Item {
                            id: tile
                            required property int index
                            required property string name
                            required property string iconName
                            required property string thumbnail
                            required property bool selected
                            required property bool isHidden
                            required property bool isDir
                            property string dragged: ""
                            width: grid.cellWidth
                            height: grid.cellHeight

                            SHighlight {
                                anchors.fill: parent
                                anchors.margins: 2
                                selected: tile.selected
                                hovered: tileMouse.containsMouse
                            }
                            Image {
                                id: picture
                                width: 56; height: 56
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 10
                                opacity: tile.isHidden ? 0.55 : 1
                                source: tile.thumbnail !== "" ? tile.thumbnail : "image://icon/" + encodeURIComponent(tile.iconName)
                                sourceSize: Qt.size(112, 112)
                                fillMode: Image.PreserveAspectFit
                                asynchronous: tile.thumbnail !== ""
                            }
                            QQC2.Label {
                                anchors { top: picture.bottom; topMargin: 4; left: parent.left; right: parent.right; margins: 5 }
                                text: tile.name
                                textFormat: Text.PlainText
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                font.pixelSize: 12
                            }
                            Item {
                                id: tileGhost
                                Drag.active: tileMouse.drag.active
                                Drag.dragType: Drag.Automatic
                                Drag.supportedActions: Qt.CopyAction
                                Drag.mimeData: ({ "text/uri-list": tile.dragged })
                            }
                            DropArea { anchors.fill: parent; enabled: tile.isDir; onDropped: drop => win.dropOn(drop, files.urlAt(tile.index)) }
                            MouseArea {
                                id: tileMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                                drag.target: tileGhost
                                preventStealing: true
                                onPressed: event => {
                                    if (event.button === Qt.MiddleButton) { if (tile.isDir) win.newTab(files.urlAt(tile.index)); return }
                                    win.press(tile.index, event)
                                    tile.dragged = event.button === Qt.LeftButton ? files.dragData(tile.index) : ""
                                }
                                onClicked: event => { if (event.button === Qt.LeftButton) win.click(tile.index, event) }
                                onDoubleClicked: event => { if (event.button === Qt.LeftButton) files.activate(tile.index) }
                            }
                        }
                    }

                    ListView {
                        id: list
                        anchors.fill: parent
                        anchors.margins: 8
                        visible: win.listView
                        focus: win.listView
                        clip: true
                        interactive: contentHeight > height
                        boundsBehavior: Flickable.StopAtBounds
                        model: files
                        keyNavigationEnabled: false
                        currentIndex: -1
                        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
                        property real kept: 0
                        Connections {
                            target: files
                            function onModelAboutToBeReset() { list.kept = list.contentY - list.originY }
                            function onModelReset() { list.forceLayout(); list.contentY = list.originY + Math.max(0, Math.min(list.kept, list.contentHeight - list.height)) }
                        }

                        delegate: SHighlight {
                            id: line
                            required property int index
                            required property string name
                            required property string iconName
                            required property string size
                            required property string modified
                            required property string kind
                            required selected
                            required property bool isHidden
                            required property bool isDir
                            property string dragged: ""
                            width: ListView.view.width
                            height: 30
                            hovered: lineMouse.containsMouse
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 14
                                spacing: 10
                                Image {
                                    Layout.preferredWidth: 20
                                    Layout.preferredHeight: 20
                                    opacity: line.isHidden ? 0.55 : 1
                                    source: "image://icon/" + encodeURIComponent(line.iconName)
                                    sourceSize: Qt.size(40, 40)
                                }
                                QQC2.Label { Layout.fillWidth: true; text: line.name; textFormat: Text.PlainText; elide: Text.ElideMiddle }
                                QQC2.Label { Layout.preferredWidth: 150; text: line.kind; elide: Text.ElideRight; opacity: 0.7 }
                                QQC2.Label { Layout.preferredWidth: 90; Layout.minimumWidth: 90; text: line.size; elide: Text.ElideRight; horizontalAlignment: Text.AlignRight; opacity: 0.7 }
                                QQC2.Label { Layout.preferredWidth: 170; Layout.minimumWidth: 170; text: line.modified; elide: Text.ElideRight; horizontalAlignment: Text.AlignRight; opacity: 0.7 }
                            }
                            Item {
                                id: lineGhost
                                Drag.active: lineMouse.drag.active
                                Drag.dragType: Drag.Automatic
                                Drag.supportedActions: Qt.CopyAction
                                Drag.mimeData: ({ "text/uri-list": line.dragged })
                            }
                            DropArea { anchors.fill: parent; enabled: line.isDir; onDropped: drop => win.dropOn(drop, files.urlAt(line.index)) }
                            MouseArea {
                                id: lineMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                                drag.target: lineGhost
                                preventStealing: true
                                onPressed: event => {
                                    if (event.button === Qt.MiddleButton) { if (line.isDir) win.newTab(files.urlAt(line.index)); return }
                                    win.press(line.index, event)
                                    line.dragged = event.button === Qt.LeftButton ? files.dragData(line.index) : ""
                                }
                                onClicked: event => { if (event.button === Qt.LeftButton) win.click(line.index, event) }
                                onDoubleClicked: event => { if (event.button === Qt.LeftButton) files.activate(line.index) }
                            }
                        }
                    }
                }

                QQC2.Label {
                    anchors.centerIn: parent
                    visible: files.count === 0 && !files.loading
                    text: files.filter !== "" || files.searching !== "" ? qsTr("Nothing matches") : files.inTrash ? qsTr("The Trash is empty") : qsTr("This folder is empty")
                    opacity: 0.5
                }
                QQC2.BusyIndicator { anchors.centerIn: parent; running: files.loading; visible: running }
            }

            // ------------------------------------------------------------ preview
            ColumnLayout {
                visible: win.showPreview
                Layout.preferredWidth: 240
                Layout.maximumWidth: 240
                Layout.fillHeight: true
                Layout.margins: 10
                spacing: 8
                Image {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 200
                    Layout.preferredHeight: win.preview.image ? 160 : 96
                    visible: win.preview.name !== undefined
                    fillMode: Image.PreserveAspectFit
                    asynchronous: !!win.preview.image
                    sourceSize: Qt.size(400, 320)
                    source: win.preview.name === undefined ? "" : win.preview.image ? win.preview.image : "image://icon/" + encodeURIComponent(win.preview.icon)
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    font.bold: win.preview.name !== undefined
                    text: win.preview.name !== undefined ? win.preview.name : qsTr("Select one file to preview it")
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    visible: win.preview.name !== undefined
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    opacity: 0.7
                    font.pixelSize: 11
                    textFormat: Text.PlainText
                    text: [win.preview.kind, win.preview.size, win.preview.modified].filter(v => !!v).join("\n")
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    textFormat: Text.PlainText
                    wrapMode: Text.WrapAnywhere
                    font { family: "monospace"; pixelSize: 11 }
                    text: win.preview.text ? win.preview.text : ""
                }
            }
            } // files and preview

            // ------------------------------------------------------------ status
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 24
                color: Qt.darker(Kirigami.Theme.backgroundColor, 1.08)
                QQC2.Label {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 10
                    width: parent.width - 20
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    font.pixelSize: 11
                    color: win.error !== "" ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                    text: win.error !== "" ? win.error
                        : files.searching !== "" && !win.hasSelection ? qsTr("%1 results for \"%2\" in this folder and below (Esc to leave)").arg(files.count).arg(files.searching)
                        : win.hasSelection ? qsTr("%1 of %2 selected").arg(files.selectionCount).arg(files.count)
                        : files.count === 1 ? qsTr("1 item") : qsTr("%1 items").arg(files.count)
                }
            }
        }
    }

    function press(row, event) {
        area.forceActiveFocus()
        view.currentIndex = row
        if (event.button === Qt.RightButton) {
            if (!files.isSelected(row)) files.select(row, false, false)
            itemMenu.popup()
        } else if (event.modifiers & (Qt.ControlModifier | Qt.ShiftModifier)) {
            files.select(row, event.modifiers & Qt.ControlModifier, event.modifiers & Qt.ShiftModifier)
        } else if (!files.isSelected(row)) {
            files.select(row, false, false)
        }
    }
    // a plain click (no drag) on one of several selected files selects just that one
    function click(row, event) {
        if (!(event.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))) files.select(row, false, false)
    }

    component Entry: SMenuItem {}

    SMenu {
        id: placeMenu
        property var place: ({})
        Entry { text: qsTr("Remove bookmark"); visible: !!placeMenu.place.bookmark; onTriggered: files.removeBookmark(placeMenu.place.row) }
        Entry { text: qsTr("Unmount"); visible: !!placeMenu.place.eject; onTriggered: files.ejectPlace(placeMenu.place.row) }
    }

    SMenu {
        id: itemMenu
        Entry { text: qsTr("Open"); onTriggered: files.activateSelection() }
        Entry { text: qsTr("Open with..."); visible: !files.inTrash; onTriggered: files.openWith() }
        Entry { text: qsTr("Open in new tab"); visible: files.selectionCount === 1 && !files.inTrash; onTriggered: win.newTab(files.urlAt(files.firstSelected())) }
        Entry { text: qsTr("Open terminal here"); visible: !files.inTrash; onTriggered: files.openTerminal() }
        Entry { text: qsTr("Restore"); visible: files.inTrash; onTriggered: files.restore() }
        Entry { text: qsTr("Cut"); visible: !files.inTrash; onTriggered: files.cut() }
        Entry { text: qsTr("Copy"); visible: !files.inTrash; onTriggered: files.copy() }
        Entry { text: qsTr("Rename..."); visible: !files.inTrash; onTriggered: win.startRename() }
        Entry { text: qsTr("Properties"); onTriggered: files.properties() }
        Entry { text: qsTr("Move to Trash"); visible: !files.inTrash; onTriggered: win.removeSelection(false) }
        Entry { text: qsTr("Delete permanently..."); onTriggered: win.removeSelection(true) }
    }

    SMenu {
        id: folderMenu
        Entry { text: qsTr("New folder..."); visible: !files.inTrash; onTriggered: win.askName(qsTr("New folder"), qsTr("New folder"), name => files.newFolder(name)) }
        Entry { text: qsTr("New text file..."); visible: !files.inTrash; onTriggered: win.askName(qsTr("New text file"), qsTr("New file.txt"), name => files.newTextFile(name)) }
        Entry { text: qsTr("Paste"); visible: !files.inTrash; onTriggered: files.paste() }
        Entry { text: qsTr("Undo"); enabled: files.canUndo; onTriggered: files.undo() }
        Entry { text: qsTr("Select all"); onTriggered: files.selectAll() }
        Entry { text: qsTr("Reload"); onTriggered: files.reload() }
        Entry { text: qsTr("Bookmark this folder"); visible: !files.inTrash; onTriggered: files.addBookmark(files.url) }
        Entry { text: qsTr("Open terminal here"); visible: !files.inTrash; onTriggered: files.openTerminal() }
        Entry { text: qsTr("Properties"); onTriggered: files.properties() }
    }

    QQC2.Dialog {
        id: nameDialog
        property var action
        anchors.centerIn: parent
        width: 360
        modal: true
        standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel
        contentItem: QQC2.TextField { id: nameField; onAccepted: nameDialog.accept() }
        onOpened: {
            nameField.forceActiveFocus()
            var dot = nameField.text.lastIndexOf(".")
            if (dot > 0) nameField.select(0, dot); else nameField.selectAll()
        }
        onAccepted: action(nameField.text)
        onClosed: win.view.forceActiveFocus()
    }

    QQC2.Dialog {
        id: confirmDialog
        property var action
        anchors.centerIn: parent
        width: 400
        modal: true
        standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel
        contentItem: QQC2.Label { id: confirmText; wrapMode: Text.Wrap; textFormat: Text.PlainText }
        onOpened: standardButton(QQC2.Dialog.Cancel).forceActiveFocus() // Enter must not delete
        onAccepted: action()
        onClosed: win.view.forceActiveFocus()
    }
}
