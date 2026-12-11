// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

    readonly property var colorKeys: ["BackgroundColor", "SurfaceColor", "AccentColor", "TextColor", "Wallpaper"]

    Item {
        width: page.availableWidth
        implicitHeight: col.implicitHeight + 120

        ColumnLayout {
            id: col
            x: Math.max(28, (parent.width - width) / 2)
            y: 36
            width: Math.min(parent.width - 56, 780)
            spacing: 18

            PageHeader {
                Layout.fillWidth: true
                title: qsTr("Appearance")
                subtitle: qsTr("The colors of the bar and the menus, and the wallpaper.")
            }

            // A small model of the bar, repainted as you type valid colors.
            Card {
                title: qsTr("Preview")
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 92
                    radius: 10
                    color: bg.swatch
                    clip: true

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 40
                        color: surface.swatch

                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            spacing: 8
                            Rectangle { width: 28; height: 28; radius: 7; color: accent.swatch }
                            Repeater {
                                model: 3
                                Rectangle {
                                    width: 28
                                    height: 28
                                    radius: 7
                                    color: Qt.alpha(textColor.swatch, 0.16)
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        anchors.bottom: parent.bottom
                                        anchors.bottomMargin: -4
                                        width: index === 0 ? 14 : 0
                                        height: 3
                                        radius: 2
                                        color: accent.swatch
                                    }
                                }
                            }
                        }
                        QQC2.Label {
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            anchors.verticalCenter: parent.verticalCenter
                            text: "12:34"
                            color: textColor.swatch
                            font.pixelSize: 13
                        }
                    }
                    QQC2.Label {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.margins: 14
                        text: qsTr("A window title")
                        color: textColor.swatch
                        font.pixelSize: 14
                    }
                }
            }

            Card {
                title: qsTr("Colors")
                SettingColor {
                    id: bg
                    key: "BackgroundColor"
                    fallback: "#1e2a3a"
                    label: qsTr("Background")
                    description: qsTr("The bar and the desktop behind the windows.")
                }
                SettingColor {
                    id: surface
                    key: "SurfaceColor"
                    fallback: "#273648"
                    label: qsTr("Surface")
                    description: qsTr("Menus, popups and panels.")
                }
                SettingColor {
                    id: accent
                    key: "AccentColor"
                    fallback: "#e8923a"
                    label: qsTr("Accent")
                    description: qsTr("The start button, the active window and highlights.")
                }
                SettingColor {
                    id: textColor
                    key: "TextColor"
                    fallback: "#f2e8da"
                    label: qsTr("Text")
                }
                QQC2.Button {
                    text: qsTr("Use the packaged colors")
                    flat: true
                    onClicked: {
                        for (const k of ["BackgroundColor", "SurfaceColor", "AccentColor", "TextColor"])
                            backend.stageReset("brand", "Branding", k)
                    }
                }
            }

            Card {
                title: qsTr("Icons")
                SettingCombo {
                    file: "globals"
                    section: "Icons"
                    key: "Theme"
                    label: qsTr("Icon theme")
                    description: qsTr("Apps you open later use it.")
                    fallback: "breeze"
                    values: catalog.iconThemes().map(t => t.value)
                    names: catalog.iconThemes().map(t => t.name)
                }
            }

            Card {
                title: qsTr("Wallpaper")
                SettingText {
                    file: "brand"
                    section: "Branding"
                    key: "Wallpaper"
                    label: qsTr("Image file")
                    description: qsTr("The full path of a PNG or JPEG. Leave it empty for the packaged wallpaper.")
                    placeholder: "/home/you/Pictures/wallpaper.png"
                    fieldWidth: 330
                }
            }
        }
    }
}
