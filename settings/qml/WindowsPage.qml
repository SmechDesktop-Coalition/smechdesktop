// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

QQC2.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

    // The right-hand title-bar buttons.  Only minimize (I), maximize (A) and close (X) are offered; any other
    // letters already in the file are kept in front of them.
    property string buttons: "IAX"
    function loadButtons() {
        buttons = backend.read("kwin", "org.kde.kdecoration2", "ButtonsOnRight", "IAX")
        minimize.checked = buttons.indexOf("I") >= 0
        maximize.checked = buttons.indexOf("A") >= 0
        close.checked = buttons.indexOf("X") >= 0
        buttonsRow.error = ""
    }
    function stageButtons() {
        const other = buttons.replace(/[IAX]/g, "")
        const s = other + (minimize.checked ? "I" : "") + (maximize.checked ? "A" : "") + (close.checked ? "X" : "")
        buttons = s
        buttonsRow.error = backend.stage("kwin", "org.kde.kdecoration2", "ButtonsOnRight", s)
    }
    Component.onCompleted: loadButtons()
    Connections {
        target: backend
        function onReloaded() { page.loadButtons() }
    }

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
                title: qsTr("Windows")
                subtitle: qsTr("How windows look and behave. KWin reloads when you apply a change.")
            }

            Card {
                title: qsTr("Title bar")
                SettingRow {
                    id: buttonsRow
                    label: qsTr("Buttons")
                    description: qsTr("Which buttons appear at the right end of a window's title bar.")
                    QQC2.CheckBox { id: minimize; text: qsTr("Minimize"); onToggled: page.stageButtons() }
                    QQC2.CheckBox { id: maximize; text: qsTr("Maximize"); onToggled: page.stageButtons() }
                    QQC2.CheckBox { id: close; text: qsTr("Close"); onToggled: page.stageButtons() }
                }
                SettingCombo {
                    file: "kwin"
                    section: "org.kde.kdecoration2"
                    key: "BorderSize"
                    label: qsTr("Window border")
                    fallback: "Normal"
                    values: ["None", "NoSides", "Tiny", "Normal", "Large", "VeryLarge", "Huge", "VeryHuge", "Oversized"]
                    names: [qsTr("None"), qsTr("No side borders"), qsTr("Tiny"), qsTr("Normal"), qsTr("Large"), qsTr("Very large"), qsTr("Huge"), qsTr("Very huge"), qsTr("Oversized")]
                }
            }

            Card {
                title: qsTr("Behavior")
                SettingCombo {
                    file: "kwin"
                    section: "Windows"
                    key: "FocusPolicy"
                    label: qsTr("Focus")
                    description: qsTr("How a window becomes the active one.")
                    fallback: "ClickToFocus"
                    values: ["ClickToFocus", "FocusFollowsMouse", "FocusUnderMouse", "FocusStrictlyUnderMouse"]
                    names: [qsTr("Click to focus"), qsTr("Focus follows the mouse"), qsTr("Focus under the mouse"), qsTr("Strictly under the mouse")]
                }
                SettingSpin {
                    file: "kwin"
                    section: "Desktops"
                    key: "Number"
                    label: qsTr("Virtual desktops")
                    description: qsTr("How many desktops you can switch between (Ctrl+F1, Ctrl+F2 ...).")
                    from: 1
                    to: 20
                    fallback: 4
                }
                SettingSwitch {
                    file: "kwin"
                    section: "Plugins"
                    key: "blurEnabled"
                    label: qsTr("Blur behind translucent surfaces")
                    description: qsTr("Used by the bar and the menus. Turn it off on slow graphics.")
                    fallback: true
                }
            }
        }
    }
}
