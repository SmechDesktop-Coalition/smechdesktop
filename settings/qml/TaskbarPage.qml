// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

QQC2.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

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
                title: qsTr("Taskbar")
                subtitle: qsTr("The bar at the bottom of the screen. It restarts when you apply a change.")
            }

            Card {
                title: qsTr("Apps")
                SettingText {
                    file: "bar"
                    section: ""
                    key: "pinned"
                    label: qsTr("Pinned apps")
                    description: qsTr("A comma-separated list. Leave it empty for the defaults, or write none to pin nothing.")
                    placeholder: "preferred://browser, applications:..."
                    fieldWidth: 330
                }
            }

            Card {
                title: qsTr("Behavior")
                SettingSwitch {
                    file: "bar"
                    section: ""
                    key: "labels"
                    label: qsTr("Text labels on task buttons")
                    description: qsTr("Show the window title next to the icon.")
                }
                SettingSwitch {
                    file: "bar"
                    section: ""
                    key: "week_starts_sunday"
                    label: qsTr("Weeks start on Sunday")
                    description: qsTr("In the calendar that opens from the clock.")
                }
                SettingText {
                    file: "bar"
                    section: ""
                    key: "network_command"
                    label: qsTr("Network settings command")
                    description: qsTr("Run when you click the network icon.")
                    placeholder: "nm-connection-editor"
                    fieldWidth: 260
                }
            }
        }
    }
}
