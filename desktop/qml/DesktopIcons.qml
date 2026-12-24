// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls
import SmechUI

Item {
    id: icons

    readonly property int cellW: 96
    readonly property int cellH: 104
    property var selected: ({})          // name -> true
    property string renaming: ""
    property string menuName: ""
    property bool menuUntrusted: false

    function select(name, toggle) {
        var s = toggle ? Object.assign({}, selected) : {}
        if (toggle && s[name]) delete s[name]
        else s[name] = true
        selected = s
    }
    function clear() { selected = ({}); renaming = "" }
    function selectRect(r) {
        var s = {}
        for (var i = 0; i < repeater.count; i++) {
            var it = repeater.itemAt(i)
            if (it.x < r.x + r.width && it.x + it.width > r.x && it.y < r.y + r.height && it.y + it.height > r.y)
                s[it.itemName] = true
        }
        selected = s
    }
    function names() { return Object.keys(selected) }

    onHeightChanged: if (height > 0) files.setRows(Math.floor(height / cellH))

    focus: true
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Delete) { files.trash(names()); clear() }
        else if (event.key === Qt.Key_F2 && names().length === 1) renaming = names()[0]
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) names().forEach(n => files.open(n))
        else if (event.key === Qt.Key_Escape) clear()
        else return
        event.accepted = true
    }

    Repeater {
        id: repeater
        model: files

        Item {
            id: tile
            required property string name
            required property string label
            required property string iconName
            required property string thumbnail
            required property int column
            required property int gridRow
            required property bool untrusted
            property alias itemName: tile.name

            width: icons.cellW
            height: icons.cellH
            x: column * icons.cellW
            y: gridRow * icons.cellH

            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: Style.radiusHighlight
                color: icons.selected[tile.name] ? Qt.rgba(1, 1, 1, 0.18) : mouse.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
            }
            Image {
                id: picture
                width: 56; height: 56
                anchors.horizontalCenter: parent.horizontalCenter
                y: 8
                source: tile.thumbnail !== "" ? tile.thumbnail : "image://icon/" + encodeURIComponent(tile.iconName)
                sourceSize: Qt.size(112, 112)
                fillMode: Image.PreserveAspectFit
                // Theme icons are pixmaps and must load on the GUI thread; only picture files load in the background.
                asynchronous: tile.thumbnail !== ""
            }
            Text {
                visible: icons.renaming !== tile.name
                anchors { top: picture.bottom; topMargin: 4; left: parent.left; right: parent.right; margins: 4 }
                text: tile.label
                color: "white"
                style: Text.Outline
                styleColor: Qt.rgba(0, 0, 0, 0.55)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                font.pixelSize: 12
            }
            MouseArea {
                id: mouse
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                drag.target: tile
                drag.threshold: 8
                drag.smoothed: false // follow the pointer exactly, without losing the first movement
                onPressed: event => {
                    icons.forceActiveFocus()
                    if (icons.renaming !== tile.name) icons.renaming = ""
                    if (event.button === Qt.RightButton) {
                        if (!icons.selected[tile.name]) icons.select(tile.name, false)
                        icons.menuName = tile.name
                        icons.menuUntrusted = tile.untrusted
                        itemMenu.popup()
                    } else if (event.modifiers & Qt.ControlModifier) {
                        icons.select(tile.name, true)
                    } else if (!icons.selected[tile.name]) {
                        icons.select(tile.name, false)
                    }
                }
                onDoubleClicked: event => { if (event.button === Qt.LeftButton) files.open(tile.name) }
                onReleased: {
                    if (!drag.active) return
                    var c = Math.round(tile.x / icons.cellW), r = Math.round(tile.y / icons.cellH)
                    // Restore the bindings first: a refused move snaps back, an accepted one updates them.
                    tile.x = Qt.binding(() => tile.column * icons.cellW)
                    tile.y = Qt.binding(() => tile.gridRow * icons.cellH)
                    files.move(tile.name, c, r)
                }
            }
            TextField {
                visible: icons.renaming === tile.name
                anchors { top: picture.bottom; topMargin: 2 }
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 12
                onVisibleChanged: if (visible) { text = tile.label; forceActiveFocus(); selectAll() }
                onAccepted: { var old = tile.name, next = text; icons.renaming = ""; icons.forceActiveFocus(); if (next !== old) files.rename(old, next) }
                Keys.onEscapePressed: { icons.renaming = ""; icons.forceActiveFocus() }
            }
        }
    }

    SMenu {
        id: itemMenu
        SMenuItem { text: qsTr("Open"); enabled: !icons.menuUntrusted; onTriggered: icons.names().forEach(n => files.open(n)) }
        SMenuItem {
            text: qsTr("Allow launching")
            visible: icons.menuUntrusted
            height: visible ? implicitHeight : 0
            onTriggered: files.allowLaunching(icons.menuName)
        }
        SMenuItem { text: qsTr("Rename"); enabled: icons.menuName !== "::home"; onTriggered: icons.renaming = icons.menuName }
        SMenuSeparator {}
        SMenuItem { text: qsTr("Move to Trash"); enabled: icons.menuName !== "::home"; onTriggered: { files.trash(icons.names()); icons.clear() } }
    }
}
