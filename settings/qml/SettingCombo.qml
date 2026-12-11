// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

SettingRow {
    id: r
    property string file
    property string section
    property string key
    property var values: []   // what is stored in the file
    property var names: []    // what the user reads
    property string fallback

    function load() {
        const v = backend.read(file, section, key, fallback)
        const i = values.indexOf(v)
        box.currentIndex = i >= 0 ? i : values.indexOf(fallback)
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.ComboBox {
        id: box
        Layout.preferredWidth: 220
        model: r.names
        onActivated: index => r.error = backend.stage(r.file, r.section, r.key, r.values[index])
    }
}
