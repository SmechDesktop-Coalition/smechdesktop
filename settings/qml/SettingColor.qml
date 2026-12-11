// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

SettingRow {
    id: r
    property string file: "brand"
    property string section: "Branding"
    property string key
    property string fallback: "#000000"
    // What the preview shows: the typed color while it is valid, the last good one otherwise.
    property color swatch: fallback

    function load() {
        const v = backend.read(file, section, key, fallback)
        field.text = v
        swatch = v
        error = ""
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    Rectangle {
        width: 34
        height: 34
        radius: 9
        color: r.swatch
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.25)
    }
    QQC2.TextField {
        id: field
        Layout.preferredWidth: 118
        font.family: "monospace"
        selectByMouse: true
        maximumLength: 7
        onTextEdited: {
            r.error = backend.stage(r.file, r.section, r.key, text)
            if (r.error === "")
                r.swatch = text
        }
    }
}
