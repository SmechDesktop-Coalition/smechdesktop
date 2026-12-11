// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

// Chooses the application for one or more file types (a browser opens http, https and html).
SettingRow {
    id: r
    property var types: []
    property var apps: catalog.apps(types[0])
    property var values: [""].concat(apps.map(a => a.value))
    property var names: [qsTr("Automatic")].concat(apps.map(a => a.name))

    function load() {
        const v = backend.read("mime", "Default Applications", types[0], "")
        box.currentIndex = Math.max(0, values.indexOf(v))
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
        onActivated: index => {
            let e = ""
            for (const t of r.types)
                e = backend.stage("mime", "Default Applications", t, r.values[index]) || e
            r.error = e
        }
    }
}
