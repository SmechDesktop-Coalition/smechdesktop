// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

Rectangle {
    id: root
    color: desktop.color

    Image {
        anchors.fill: parent
        source: desktop.wallpaper
        asynchronous: true
        cache: false
        fillMode: desktop.mode === "fit" ? Image.PreserveAspectFit
                : desktop.mode === "stretch" ? Image.Stretch
                : desktop.mode === "tile" ? Image.Tile
                : desktop.mode === "center" ? Image.Pad
                : Image.PreserveAspectCrop
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        cursorShape: Qt.ArrowCursor
        onClicked: menu.popup()
    }

    Menu {
        id: menu
        MenuItem { text: qsTr("New folder"); onTriggered: desktop.newFolder() }
        MenuItem { text: qsTr("New text file"); onTriggered: desktop.newTextFile() }
        MenuItem { text: qsTr("Open terminal here"); onTriggered: desktop.openTerminal() }
        MenuSeparator {}
        MenuItem { text: qsTr("Change wallpaper…"); onTriggered: picker.open() }
        Menu {
            title: qsTr("Wallpaper fit")
            MenuItem { text: qsTr("Fill"); checkable: true; checked: desktop.mode === "fill"; onTriggered: desktop.setMode("fill") }
            MenuItem { text: qsTr("Fit"); checkable: true; checked: desktop.mode === "fit"; onTriggered: desktop.setMode("fit") }
            MenuItem { text: qsTr("Center"); checkable: true; checked: desktop.mode === "center"; onTriggered: desktop.setMode("center") }
            MenuItem { text: qsTr("Stretch"); checkable: true; checked: desktop.mode === "stretch"; onTriggered: desktop.setMode("stretch") }
            MenuItem { text: qsTr("Tile"); checkable: true; checked: desktop.mode === "tile"; onTriggered: desktop.setMode("tile") }
        }
        MenuSeparator {}
        MenuItem { text: qsTr("Display settings"); onTriggered: desktop.openSettings("display") }
        MenuItem { text: qsTr("Settings"); onTriggered: desktop.openSettings("") }
    }

    FileDialog {
        id: picker
        title: qsTr("Change wallpaper")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp *.svg)")]
        onAccepted: desktop.setWallpaper(selectedFile.toString())
    }
}
