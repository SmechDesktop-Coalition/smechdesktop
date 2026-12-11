// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2

SettingRow {
    id: r
    property string entryId

    function load() {
        sw.checked = backend.read("autostart:" + entryId, "Desktop Entry", "Hidden", "false") !== "true"
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.Switch {
        id: sw
        onToggled: r.error = backend.stage("autostart:" + r.entryId, "Desktop Entry", "Hidden", checked ? "false" : "true")
    }
}
