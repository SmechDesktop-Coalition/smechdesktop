// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import SmechUI

QQC2.ApplicationWindow {
    id: win

    width: 1000
    height: 680
    minimumWidth: 780
    minimumHeight: 520
    visible: true
    title: qsTr("SmechDesktop Settings")
    color: Kirigami.Theme.backgroundColor

    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    Kirigami.Theme.inherit: false

    property int current: 0
    property string applyError: ""

    readonly property var sections: [
        { name: qsTr("Taskbar"), icon: "view-list-icons", hint: qsTr("Pinned apps and behavior") },
        { name: qsTr("Appearance"), icon: "preferences-desktop-color", hint: qsTr("Colors, icons, wallpaper") },
        { name: qsTr("Windows"), icon: "preferences-system-windows", hint: qsTr("Buttons, borders, desktops") },
        { name: qsTr("Fonts"), icon: "preferences-desktop-font", hint: qsTr("Text in apps") },
        { name: qsTr("Input"), icon: "input-keyboard", hint: qsTr("Keyboard and cursor") },
        { name: qsTr("Applications"), icon: "preferences-desktop-default-applications", hint: qsTr("Defaults and startup") },
        { name: qsTr("Session"), icon: "system-lock-screen", hint: qsTr("Lock, notifications, region") },
        { name: qsTr("Display"), icon: "video-display", hint: qsTr("Monitors and their layout") },
        { name: qsTr("System"), icon: "computer", hint: qsTr("Hardware and software") },
        { name: qsTr("Shortcuts"), icon: "preferences-desktop-keyboard-shortcuts", hint: qsTr("Global keys") }
    ]

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ---------------------------------------------------------------- sidebar
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 248
            color: Qt.darker(Kirigami.Theme.backgroundColor, 1.18)

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 12
                    Layout.bottomMargin: 22
                    Layout.leftMargin: 8
                    spacing: 10
                    Image {
                        source: "smechdesktop-settings.svg"
                        sourceSize: Qt.size(68, 68)
                        Layout.preferredWidth: 34
                        Layout.preferredHeight: 34
                    }
                    ColumnLayout {
                    spacing: 0
                    QQC2.Label {
                        text: qsTr("SmechDesktop")
                        font.pixelSize: 18
                        font.weight: Font.DemiBold
                        color: Kirigami.Theme.textColor
                    }
                    QQC2.Label {
                        text: qsTr("Settings")
                        font.pixelSize: 13
                        color: Kirigami.Theme.highlightColor
                    }
                    }
                }

                Repeater {
                    model: win.sections
                    delegate: Rectangle {
                        id: item
                        required property int index
                        required property var modelData
                        readonly property bool selected: win.current === index

                        Layout.fillWidth: true
                        Layout.preferredHeight: 44
                        radius: Style.radiusHighlight
                        color: selected ? Qt.alpha(Kirigami.Theme.highlightColor, 0.16)
                                        : (hover.hovered ? Qt.alpha(Kirigami.Theme.textColor, 0.06) : "transparent")
                        Behavior on color { ColorAnimation { duration: 120 } }

                        Rectangle {
                            width: 3
                            height: item.selected ? 24 : 0
                            radius: 2
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            color: Kirigami.Theme.highlightColor
                            Behavior on height { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 12
                            spacing: 12
                            Kirigami.Icon {
                                source: item.modelData.icon
                                implicitWidth: 22
                                implicitHeight: 22
                                color: item.selected ? Kirigami.Theme.highlightColor : Kirigami.Theme.textColor
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                QQC2.Label {
                                    text: item.modelData.name
                                    font.pixelSize: 14
                                    font.weight: item.selected ? Font.DemiBold : Font.Normal
                                    color: Kirigami.Theme.textColor
                                }
                                QQC2.Label {
                                    text: item.modelData.hint
                                    font.pixelSize: 11
                                    color: Kirigami.Theme.disabledTextColor
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }

                        HoverHandler { id: hover }
                        TapHandler { onTapped: win.current = item.index }
                    }
                }

                Item { Layout.fillHeight: true }

                QQC2.Label {
                    Layout.leftMargin: 8
                    Layout.bottomMargin: 4
                    text: qsTr("Changes are applied when you press Apply.")
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                    font.pixelSize: 11
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }

        // ---------------------------------------------------------------- content
        Item {
            id: content
            Layout.fillWidth: true
            Layout.fillHeight: true

            StackLayout {
                anchors.fill: parent
                currentIndex: win.current
                TaskbarPage {}
                AppearancePage {}
                WindowsPage {}
                FontsPage {}
                InputPage {}
                ApplicationsPage {}
                SessionPage {}
                DisplayPage {}
                SystemPage {}
                ShortcutsPage {}
            }

            // Saved / restarted notice, top right
            Rectangle {
                id: toast
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: 18
                width: toastLabel.implicitWidth + 32
                height: 38
                radius: 19
                color: Kirigami.Theme.highlightColor
                opacity: 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 200 } }
                QQC2.Label {
                    id: toastLabel
                    anchors.centerIn: parent
                    text: backend.note
                    color: Kirigami.Theme.highlightedTextColor
                    font.pixelSize: 13
                }
                Timer { id: toastTimer; interval: 3200; onTriggered: toast.opacity = 0 }
            }
            Connections {
                target: backend
                function onNoteChanged() {
                    toast.opacity = 1
                    toastTimer.restart()
                }
            }

            // Apply bar: slides up only when there is something to apply
            Rectangle {
                id: bar
                readonly property bool shown: backend.pendingCount > 0
                width: Math.min(parent.width - 64, 620)
                height: 60
                radius: Style.radiusCard
                anchors.horizontalCenter: parent.horizontalCenter
                y: shown ? parent.height - height - 22 : parent.height + 24
                opacity: shown ? 1 : 0
                color: Qt.lighter(Kirigami.Theme.backgroundColor, 1.35)
                border.width: 1
                border.color: Qt.alpha(Kirigami.Theme.highlightColor, 0.55)
                Behavior on y { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                Behavior on opacity { NumberAnimation { duration: 180 } }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 12
                    spacing: 12
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        QQC2.Label {
                            text: backend.pendingCount === 1 ? qsTr("1 unsaved change") : qsTr("%1 unsaved changes").arg(backend.pendingCount)
                            font.weight: Font.DemiBold
                            font.pixelSize: 14
                            color: Kirigami.Theme.textColor
                        }
                        QQC2.Label {
                            visible: win.applyError.length > 0
                            text: win.applyError
                            font.pixelSize: 11
                            color: Kirigami.Theme.negativeTextColor
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                    QQC2.Button {
                        text: qsTr("Discard")
                        flat: true
                        onClicked: {
                            win.applyError = ""
                            backend.discard()
                        }
                    }
                    QQC2.Button {
                        text: qsTr("Apply")
                        highlighted: true
                        onClicked: win.applyError = backend.apply()
                    }
                }
            }
        }
    }
}
