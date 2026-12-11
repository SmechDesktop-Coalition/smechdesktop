// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2

SettingRow {
    id: r
    property string file
    property string section
    property string key
    property bool fallback: false

    function load() {
        sw.checked = backend.read(file, section, key, fallback ? "true" : "false") === "true"
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.Switch {
        id: sw
        onToggled: r.error = backend.stage(r.file, r.section, r.key, checked ? "true" : "false")
    }
}
