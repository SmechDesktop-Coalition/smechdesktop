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
                title: qsTr("Fonts")
                subtitle: qsTr("The fonts apps use. Apps you open later pick up a change.")
            }
            Card {
                title: qsTr("Fonts")
                SettingFont { key: "font"; label: qsTr("General"); description: qsTr("Windows, buttons and most text.") }
                SettingFont { key: "menuFont"; label: qsTr("Menu") }
                SettingFont { key: "toolBarFont"; label: qsTr("Toolbar") }
                SettingFont { key: "smallestReadableFont"; label: qsTr("Small"); description: qsTr("The smallest text that is still read, such as captions."); fallback: "Noto Sans,8,-1,5,400,0,0,0,0,0,0,0,0,0,0,1" }
                SettingFont { key: "fixed"; fixedOnly: true; label: qsTr("Fixed width"); description: qsTr("Terminals and code."); fallback: "Monospace,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1" }
            }
        }
    }
}
