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
    property string placeholder
    property int fieldWidth: 260

    function load() {
        field.text = backend.read(file, section, key, "")
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.TextField {
        id: field
        Layout.preferredWidth: r.fieldWidth
        placeholderText: r.placeholder
        selectByMouse: true
        onTextEdited: r.error = backend.stage(r.file, r.section, r.key, text)
    }
}
