// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2

SettingRow {
    id: r
    property string file
    property string section
    property string key
    property int from: 1
    property int to: 20
    property int fallback: 1
    property int step: 1
    property int scale: 1   // the file stores value * scale (milliseconds for seconds)

    function load() {
        spin.value = Math.round(parseInt(backend.read(file, section, key, String(fallback * scale))) / scale)
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.SpinBox {
        id: spin
        from: r.from
        to: r.to
        stepSize: r.step
        editable: true
        onValueModified: r.error = backend.stage(r.file, r.section, r.key, String(value * r.scale))
    }
}
