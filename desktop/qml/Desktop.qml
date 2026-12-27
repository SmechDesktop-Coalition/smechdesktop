// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import SmechUI

Rectangle {
    id: root
    color: desktop.color

    Image {
        anchors.fill: parent
        source: desktop.perOutput[outputName] || desktop.wallpaper
        asynchronous: true
        cache: false
        fillMode: desktop.mode === "fit" ? Image.PreserveAspectFit
                : desktop.mode === "stretch" ? Image.Stretch
                : desktop.mode === "tile" ? Image.Tile
                : desktop.mode === "center" ? Image.Pad
                : Image.PreserveAspectCrop
    }

    // Below the icons: right-click for the desktop menu, drag for a selection rectangle.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.ArrowCursor
        property point from
        onPressed: event => {
            icons.clear()
            icons.forceActiveFocus()
            if (event.button === Qt.RightButton) { menu.popup(); return }
            from = Qt.point(event.x, event.y)
            band.x = event.x; band.y = event.y; band.width = 0; band.height = 0
        }
        onPositionChanged: event => {
            if (!(pressedButtons & Qt.LeftButton)) return
            band.x = Math.min(from.x, event.x); band.y = Math.min(from.y, event.y)
            band.width = Math.abs(event.x - from.x); band.height = Math.abs(event.y - from.y)
            icons.selectRect(Qt.rect(band.x - icons.x, band.y - icons.y, band.width, band.height))
        }
        onReleased: { band.width = 0; band.height = 0 }
    }

    DesktopIcons {
        id: icons
        visible: showIcons
        anchors { fill: parent; margins: 8; bottomMargin: 64 } // the surface also lies under the taskbar
    }

    Rectangle {
        id: band
        visible: width > 0 && height > 0
        color: Qt.rgba(1, 1, 1, 0.12)
        border.color: Qt.rgba(1, 1, 1, 0.5)
    }

    SMenu {
        id: menu
        SMenuItem { text: qsTr("New folder"); onTriggered: desktop.newFolder() }
        SMenuItem { text: qsTr("New text file"); onTriggered: desktop.newTextFile() }
        SMenuItem { text: qsTr("Open terminal here"); onTriggered: desktop.openTerminal() }
        SMenuSeparator {}
        SMenuItem { text: qsTr("Change wallpaper…"); onTriggered: { picker.thisScreen = false; picker.open() } }
        SMenuItem {
            text: qsTr("Wallpaper for this screen…")
            visible: severalOutputs
            height: visible ? implicitHeight : 0
            onTriggered: { picker.thisScreen = true; picker.open() }
        }
        SMenuItem { text: qsTr("Wallpaper slideshow from a folder…"); onTriggered: folderPicker.open() }
        SMenuItem {
            text: qsTr("Next wallpaper")
            visible: desktop.slideshow
            height: visible ? implicitHeight : 0
            onTriggered: desktop.nextWallpaper()
        }
        SMenuItem {
            text: qsTr("Stop slideshow")
            visible: desktop.slideshow
            height: visible ? implicitHeight : 0
            onTriggered: desktop.stopSlideshow()
        }
        SMenu {
            title: qsTr("Wallpaper fit")
            SMenuItem { text: qsTr("Fill"); checkable: true; checked: desktop.mode === "fill"; onTriggered: desktop.setMode("fill") }
            SMenuItem { text: qsTr("Fit"); checkable: true; checked: desktop.mode === "fit"; onTriggered: desktop.setMode("fit") }
            SMenuItem { text: qsTr("Center"); checkable: true; checked: desktop.mode === "center"; onTriggered: desktop.setMode("center") }
            SMenuItem { text: qsTr("Stretch"); checkable: true; checked: desktop.mode === "stretch"; onTriggered: desktop.setMode("stretch") }
            SMenuItem { text: qsTr("Tile"); checkable: true; checked: desktop.mode === "tile"; onTriggered: desktop.setMode("tile") }
        }
        SMenuSeparator {}
        SMenuItem { text: qsTr("Display settings"); onTriggered: desktop.openSettings("display") }
        SMenuItem { text: qsTr("Settings"); onTriggered: desktop.openSettings("") }
    }

    FileDialog {
        id: picker
        property bool thisScreen: false
        title: qsTr("Change wallpaper")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp *.svg)")]
        onAccepted: thisScreen ? desktop.setOutputWallpaper(outputName, selectedFile.toString())
                               : desktop.setWallpaper(selectedFile.toString())
    }

    FolderDialog {
        id: folderPicker
        title: qsTr("Wallpaper slideshow")
        onAccepted: desktop.setSlideshow(selectedFolder.toString())
    }
}
