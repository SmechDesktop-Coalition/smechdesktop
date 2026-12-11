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

    property var all: catalog.layouts()
    property var current: []     // the layout codes in use, in order
    property string layoutError: ""

    function nameOf(code) {
        for (const l of all)
            if (l.value === code)
                return l.name
        return code
    }
    function load() {
        current = backend.read("kbd", "Layout", "LayoutList", "us").split(",").filter(c => c.length > 0)
        layoutError = ""
    }
    function stageList() {
        layoutError = backend.stage("kbd", "Layout", "LayoutList", current.join(","))
    }
    function move(i, d) {
        const a = current.slice()
        const t = a[i]; a[i] = a[i + d]; a[i + d] = t
        current = a
        stageList()
    }
    function removeAt(i) {
        const a = current.slice()
        a.splice(i, 1)
        current = a
        stageList()
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { page.load() }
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
                title: qsTr("Input")
                subtitle: qsTr("Keyboard layouts and the mouse cursor.")
            }

            Card {
                title: qsTr("Keyboard layouts")
                Repeater {
                    model: page.current
                    delegate: RowLayout {
                        id: lrow
                        required property int index
                        required property string modelData
                        Layout.fillWidth: true
                        spacing: 8
                        QQC2.Label {
                            text: (lrow.index + 1) + "."
                            color: Kirigami.Theme.disabledTextColor
                            Layout.preferredWidth: 22
                        }
                        QQC2.Label {
                            text: page.nameOf(lrow.modelData)
                            font.pixelSize: 14
                            Layout.fillWidth: true
                            color: Kirigami.Theme.textColor
                        }
                        QQC2.Label { text: lrow.modelData; color: Kirigami.Theme.disabledTextColor; font.family: "monospace" }
                        QQC2.Button { text: "\u2191"; flat: true; enabled: lrow.index > 0; onClicked: page.move(lrow.index, -1) }
                        QQC2.Button { text: "\u2193"; flat: true; enabled: lrow.index < page.current.length - 1; onClicked: page.move(lrow.index, 1) }
                        QQC2.Button { text: "\u2715"; flat: true; enabled: page.current.length > 1; onClicked: page.removeAt(lrow.index) }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    QQC2.ComboBox {
                        id: addBox
                        Layout.fillWidth: true
                        model: page.all.map(l => l.name)
                    }
                    QQC2.Button {
                        text: qsTr("Add layout")
                        enabled: page.current.length < 4 && page.current.indexOf(page.all[addBox.currentIndex].value) < 0
                        onClicked: {
                            page.current = page.current.concat([page.all[addBox.currentIndex].value])
                            page.stageList()
                        }
                    }
                }
                QQC2.Label {
                    visible: page.layoutError.length > 0
                    text: page.layoutError
                    color: Kirigami.Theme.negativeTextColor
                    font.pixelSize: 12
                }
                SettingCombo {
                    file: "kbd"
                    section: "Layout"
                    key: "Options"
                    label: qsTr("Switch layouts with")
                    description: qsTr("The shortcut that moves to the next layout in the list.")
                    fallback: ""
                    values: ["", "grp:alt_shift_toggle", "grp:ctrl_shift_toggle", "grp:win_space_toggle", "grp:alt_space_toggle", "grp:ctrl_alt_toggle", "grp:caps_toggle"]
                    names: [qsTr("Nothing"), qsTr("Alt + Shift"), qsTr("Ctrl + Shift"), qsTr("Super + Space"), qsTr("Alt + Space"), qsTr("Ctrl + Alt"), qsTr("Caps Lock")]
                }
            }

            Card {
                title: qsTr("Cursor")
                SettingCombo {
                    file: "input"
                    section: "Mouse"
                    key: "cursorTheme"
                    label: qsTr("Cursor theme")
                    fallback: "breeze_cursors"
                    values: catalog.cursorThemes().map(t => t.value)
                    names: catalog.cursorThemes().map(t => t.name)
                }
                SettingSpin {
                    file: "input"
                    section: "Mouse"
                    key: "cursorSize"
                    label: qsTr("Cursor size")
                    description: qsTr("In pixels.")
                    from: 16
                    to: 128
                    step: 8
                    fallback: 24
                }
            }
        }
    }
}
