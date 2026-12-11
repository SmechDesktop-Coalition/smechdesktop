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
                title: qsTr("Session")
                subtitle: qsTr("The screen lock, notifications and your region.")
            }

            Card {
                title: qsTr("Screen lock")
                SettingSpin {
                    file: "lock"
                    section: ""
                    key: "idle_minutes"
                    label: qsTr("Lock after")
                    description: qsTr("Minutes without activity. 0 turns the automatic lock off. You can always lock with Super + L.")
                    from: 0
                    to: 720
                    fallback: 10
                }
            }

            Card {
                title: qsTr("Notifications")
                SettingSpin {
                    file: "mako"
                    section: ""
                    key: "default-timeout"
                    label: qsTr("Show each notification for")
                    description: qsTr("Seconds. 0 keeps a notification until you close it.")
                    from: 0
                    to: 600
                    scale: 1000
                    fallback: 6
                }
                SettingCombo {
                    file: "mako"
                    section: ""
                    key: "anchor"
                    label: qsTr("Position")
                    fallback: "top-right"
                    values: ["top-left", "top-center", "top-right", "center-left", "center", "center-right", "bottom-left", "bottom-center", "bottom-right"]
                    names: [qsTr("Top left"), qsTr("Top center"), qsTr("Top right"), qsTr("Middle left"), qsTr("Middle"), qsTr("Middle right"), qsTr("Bottom left"), qsTr("Bottom center"), qsTr("Bottom right")]
                }
            }

            Card {
                title: qsTr("Region")
                SettingCombo {
                    file: "globals"
                    section: "Formats"
                    key: "LANG"
                    label: qsTr("Numbers, dates and currency")
                    description: qsTr("Only the formats; the language of the system is not changed. Apps you open later use it.")
                    fallback: ""
                    values: [""].concat(catalog.locales().map(l => l.value))
                    names: [qsTr("System default")].concat(catalog.locales().map(l => l.name))
                }
            }
        }
    }
}
