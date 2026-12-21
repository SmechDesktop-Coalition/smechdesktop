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

    // The monitors as they are being edited; the display backend only changes when "Apply" is pressed.
    property var draft: []
    property int rev: 0               // bumped on every edit so the bindings below re-read the draft
    property int countdown: 0         // seconds left to keep the new settings (0: nothing to confirm)
    property string failure: ""

    readonly property var scales: [0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3]
    readonly property var rotations: [1, 2, 4, 8]
    readonly property var rotationNames: [qsTr("Normal"), qsTr("Left"), qsTr("Upside down"), qsTr("Right")]
    readonly property var places: ["right", "left", "above", "below"]
    readonly property var placeNames: [qsTr("Right of"), qsTr("Left of"), qsTr("Above"), qsTr("Below")]

    function primaryName() {
        for (let i = 0; i < draft.length; i++)
            if (draft[i].enabled && draft[i].primary)
                return draft[i].name
        return draft.length ? draft[0].name : ""
    }
    function load() {
        display.refresh()
        const o = display.outputs()
        const p = o.find(x => x.enabled && x.primary)
        for (const x of o) {
            x.place = "right"
            x.anchor = p ? p.name : ""
            if (p && x !== p && x.enabled) {
                // infer the arrangement from where the monitor is now
                if (x.x + 1 >= p.x + p.width / p.scale) x.place = "right"
                else if (x.x + x.width / x.scale <= p.x + 1) x.place = "left"
                else if (x.y + x.height / x.scale <= p.y + 1) x.place = "above"
                else x.place = "below"
            }
        }
        draft = o
        rev++
    }
    function edit(i, key, value) {
        draft[i][key] = value
        rev++
    }
    function makePrimary(i) {
        for (let k = 0; k < draft.length; k++)
            draft[k].primary = (k === i)
        draft[i].enabled = true
        rev++
    }
    function sizes(i) {
        const seen = {}, list = []
        for (const m of draft[i].modes) {
            const key = m.width + "x" + m.height
            if (!seen[key]) { seen[key] = true; list.push({ w: m.width, h: m.height }) }
        }
        list.sort((a, b) => b.w * b.h - a.w * a.h)
        return list
    }
    function refreshes(i, w, h) {
        return draft[i].modes.filter(m => m.width === w && m.height === h).sort((a, b) => b.refresh - a.refresh)
    }
    function setSize(i, w, h) {
        const r = refreshes(i, w, h)
        if (!r.length) return
        const d = draft[i]
        d.modeId = r[0].id
        d.width = w
        d.height = h
        d.refresh = r[0].refresh
        rev++
    }
    function setRefresh(i, modeId) {
        const m = draft[i].modes.find(x => x.id === modeId)
        if (!m) return
        draft[i].modeId = m.id
        draft[i].refresh = m.refresh
        rev++
    }
    function apply() {
        failure = display.apply(draft)
        if (failure === "") {
            countdown = 15
            confirmTimer.start()
        }
        load()
    }
    function keepSettings() {
        confirmTimer.stop()
        countdown = 0
        display.keep()
    }
    function revertSettings() {
        confirmTimer.stop()
        countdown = 0
        failure = display.revert()
        load()
    }

    Timer {
        id: confirmTimer
        interval: 1000
        repeat: true
        onTriggered: {
            page.countdown--
            if (page.countdown <= 0)
                page.revertSettings() // nobody answered: go back to what worked
        }
    }
    Component.onCompleted: load()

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
                title: qsTr("Display")
                subtitle: qsTr("Your monitors: resolution, scale, rotation and how they are arranged.")
            }

            // ---- confirmation after Apply
            Rectangle {
                visible: page.countdown > 0
                Layout.fillWidth: true
                implicitHeight: confirmRow.implicitHeight + 28
                radius: 14
                color: Qt.alpha(Kirigami.Theme.highlightColor, 0.16)
                border.width: 1
                border.color: Qt.alpha(Kirigami.Theme.highlightColor, 0.6)
                RowLayout {
                    id: confirmRow
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("Keep these display settings? Going back in %1 seconds.").arg(page.countdown)
                        font.pixelSize: 14
                        color: Kirigami.Theme.textColor
                    }
                    QQC2.Button { text: qsTr("Go back"); flat: true; onClicked: page.revertSettings() }
                    QQC2.Button { text: qsTr("Keep"); highlighted: true; onClicked: page.keepSettings() }
                }
            }

            Card {
                visible: !display.available
                title: qsTr("Not available")
                QQC2.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: display.error.length > 0 ? display.error : qsTr("The display settings could not be read.")
                    color: Kirigami.Theme.textColor
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("This page needs the kscreen-doctor tool (package libkscreen-bin) and a running KWin session.")
                    font.pixelSize: 12
                    color: Kirigami.Theme.disabledTextColor
                }
                QQC2.Button { text: qsTr("Try again"); onClicked: page.load() }
            }

            // ---- arrangement preview
            Card {
                visible: display.available && page.draft.length > 0
                title: qsTr("Arrangement")
                Item {
                    id: preview
                    Layout.fillWidth: true
                    Layout.preferredHeight: 170
                    readonly property var laid: { page.rev; return display.resolve(page.draft) }
                    readonly property var shown: laid.filter(o => o.enabled)
                    function extent() {
                        let w = 1, h = 1
                        for (const o of shown) {
                            const sw = (o.rotation === 2 || o.rotation === 8 ? o.height : o.width) / o.scale
                            const sh = (o.rotation === 2 || o.rotation === 8 ? o.width : o.height) / o.scale
                            w = Math.max(w, o.x + sw)
                            h = Math.max(h, o.y + sh)
                        }
                        return Qt.size(w, h)
                    }
                    readonly property size box: { page.rev; return extent() }
                    readonly property real k: Math.min((width - 24) / box.width, (height - 24) / box.height)
                    Repeater {
                        model: preview.shown
                        delegate: Rectangle {
                            required property var modelData
                            readonly property bool turned: modelData.rotation === 2 || modelData.rotation === 8
                            x: (preview.width - preview.box.width * preview.k) / 2 + modelData.x * preview.k
                            y: (preview.height - preview.box.height * preview.k) / 2 + modelData.y * preview.k
                            width: (turned ? modelData.height : modelData.width) / modelData.scale * preview.k
                            height: (turned ? modelData.width : modelData.height) / modelData.scale * preview.k
                            radius: 6
                            color: modelData.primary ? Qt.alpha(Kirigami.Theme.highlightColor, 0.35) : Qt.alpha(Kirigami.Theme.textColor, 0.1)
                            border.width: 2
                            border.color: modelData.primary ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.35)
                            QQC2.Label {
                                anchors.centerIn: parent
                                text: modelData.name + (modelData.primary ? "  ★" : "")
                                font.pixelSize: 12
                                color: Kirigami.Theme.textColor
                            }
                        }
                    }
                }
            }

            // ---- one card per monitor
            Repeater {
                model: display.available ? page.draft.length : 0
                delegate: Card {
                    id: mon
                    required property int index
                    readonly property var o: { page.rev; return page.draft[index] }
                    readonly property bool on: o.enabled
                    title: o.name + (o.primary ? qsTr("  ·  primary") : "")

                    SettingRow {
                        label: qsTr("Turn on")
                        description: qsTr("A monitor that is off shows nothing and is ignored by the desktop.")
                        QQC2.Switch {
                            checked: mon.on
                            onToggled: {
                                page.edit(mon.index, "enabled", checked)
                                if (!checked && mon.o.primary) {
                                    const other = page.draft.findIndex((x, k) => k !== mon.index && x.enabled)
                                    if (other >= 0) page.makePrimary(other)
                                }
                            }
                        }
                    }
                    SettingRow {
                        visible: mon.on
                        label: qsTr("Resolution")
                        QQC2.ComboBox {
                            Layout.preferredWidth: 220
                            readonly property var list: { page.rev; return page.sizes(mon.index) }
                            model: list.map(s => s.w + " × " + s.h)
                            currentIndex: { page.rev; return Math.max(0, list.findIndex(s => s.w === mon.o.width && s.h === mon.o.height)) }
                            onActivated: i => page.setSize(mon.index, list[i].w, list[i].h)
                        }
                    }
                    SettingRow {
                        visible: mon.on
                        label: qsTr("Refresh rate")
                        QQC2.ComboBox {
                            Layout.preferredWidth: 220
                            readonly property var list: { page.rev; return page.refreshes(mon.index, mon.o.width, mon.o.height) }
                            model: list.map(m => m.refresh.toFixed(2).replace(/\.?0+$/, "") + " Hz")
                            currentIndex: { page.rev; return Math.max(0, list.findIndex(m => m.id === mon.o.modeId)) }
                            onActivated: i => page.setRefresh(mon.index, list[i].id)
                        }
                    }
                    SettingRow {
                        visible: mon.on
                        label: qsTr("Scale")
                        description: qsTr("Makes everything on this monitor larger. Fractions such as 125% and 150% work.")
                        QQC2.ComboBox {
                            Layout.preferredWidth: 220
                            model: page.scales.map(s => Math.round(s * 100) + "%")
                            currentIndex: { page.rev; return Math.max(0, page.scales.indexOf(mon.o.scale)) }
                            onActivated: i => page.edit(mon.index, "scale", page.scales[i])
                        }
                    }
                    SettingRow {
                        visible: mon.on
                        label: qsTr("Rotation")
                        QQC2.ComboBox {
                            Layout.preferredWidth: 220
                            model: page.rotationNames
                            currentIndex: { page.rev; return Math.max(0, page.rotations.indexOf(mon.o.rotation)) }
                            onActivated: i => page.edit(mon.index, "rotation", page.rotations[i])
                        }
                    }
                    SettingRow {
                        visible: mon.on && !mon.o.primary
                        label: qsTr("Position")
                        QQC2.ComboBox {
                            Layout.preferredWidth: 130
                            model: page.placeNames
                            currentIndex: { page.rev; return Math.max(0, page.places.indexOf(mon.o.place)) }
                            onActivated: i => page.edit(mon.index, "place", page.places[i])
                        }
                        QQC2.ComboBox {
                            Layout.preferredWidth: 130
                            readonly property var names: { page.rev; return page.draft.filter((x, k) => k !== mon.index && x.enabled).map(x => x.name) }
                            model: names
                            currentIndex: { page.rev; return Math.max(0, names.indexOf(mon.o.anchor)) }
                            onActivated: i => page.edit(mon.index, "anchor", names[i])
                        }
                    }
                    SettingRow {
                        visible: mon.on
                        label: qsTr("Main monitor")
                        description: qsTr("The taskbar's tray and the start menu go to the main monitor first.")
                        QQC2.Switch {
                            checked: mon.o.primary
                            enabled: !mon.o.primary
                            onToggled: if (checked) page.makePrimary(mon.index)
                        }
                    }
                }
            }

            QQC2.Label {
                visible: page.failure.length > 0
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: page.failure
                color: Kirigami.Theme.negativeTextColor
            }

            RowLayout {
                visible: display.available
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                QQC2.Button { text: qsTr("Reset"); flat: true; onClicked: page.load() }
                QQC2.Button { text: qsTr("Apply display settings"); highlighted: true; enabled: page.countdown === 0; onClicked: page.apply() }
            }
        }
    }
}
