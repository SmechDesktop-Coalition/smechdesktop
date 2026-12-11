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
    property var startup: catalog.autostart()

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
                title: qsTr("Applications")
                subtitle: qsTr("Which app opens what, and what starts when you log in.")
            }

            Card {
                title: qsTr("Default applications")
                SettingApp { label: qsTr("Web browser"); types: ["x-scheme-handler/http", "x-scheme-handler/https", "text/html"] }
                SettingApp { label: qsTr("File manager"); types: ["inode/directory"] }
                SettingApp { label: qsTr("Email"); types: ["x-scheme-handler/mailto"] }
                SettingApp { label: qsTr("Text editor"); types: ["text/plain"] }
                SettingApp { label: qsTr("PDF viewer"); types: ["application/pdf"] }
                SettingApp { label: qsTr("Image viewer"); types: ["image/png", "image/jpeg"] }
                SettingApp { label: qsTr("Video player"); types: ["video/mp4"] }
                SettingApp { label: qsTr("Music player"); types: ["audio/mpeg"] }
                SettingCombo {
                    file: "globals"
                    section: "General"
                    key: "TerminalService"
                    label: qsTr("Terminal")
                    fallback: ""
                    values: [""].concat(catalog.terminals().map(t => t.value))
                    names: [qsTr("Automatic")].concat(catalog.terminals().map(t => t.name))
                }
            }

            Card {
                title: qsTr("Startup applications")
                QQC2.Label {
                    visible: page.startup.length === 0
                    text: qsTr("Nothing starts automatically.")
                    color: Kirigami.Theme.disabledTextColor
                }
                Repeater {
                    model: page.startup
                    delegate: StartupRow {
                        required property var modelData
                        entryId: modelData.id
                        label: modelData.name
                        description: modelData.comment
                    }
                }
                QQC2.Label {
                    text: qsTr("Changes to startup applications apply at your next login.")
                    font.pixelSize: 12
                    color: Kirigami.Theme.disabledTextColor
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
        }
    }
}
