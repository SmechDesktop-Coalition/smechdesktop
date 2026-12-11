// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

// A KDE font description is "Family,size,-1,5,400,0,0,0,0,0,0,0,0,0,0,1": the family and the size are the parts people
// choose; the other fields of an existing value are kept as they are.
SettingRow {
    id: r
    property string key
    property bool fixedOnly: false
    property string fallback: "Noto Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"
    property var families: catalog.fontFamilies(fixedOnly)
    property string tail: ",-1,5,400,0,0,0,0,0,0,0,0,0,0,1"

    function load() {
        const parts = backend.read("globals", "General", key, fallback).split(",")
        const fam = parts[0]
        if (families.indexOf(fam) < 0)
            families = [fam].concat(families)
        familyBox.model = families
        familyBox.currentIndex = families.indexOf(fam)
        size.value = parseInt(parts[1]) || 10
        tail = parts.length > 2 ? "," + parts.slice(2).join(",") : ",-1,5,400,0,0,0,0,0,0,0,0,0,0,1"
        error = ""
    }
    function stageNow() {
        error = backend.stage("globals", "General", key, familyBox.currentText + "," + size.value + tail)
    }
    Component.onCompleted: load()
    Connections {
        target: backend
        function onReloaded() { r.load() }
    }

    QQC2.ComboBox {
        id: familyBox
        Layout.preferredWidth: 230
        onActivated: r.stageNow()
    }
    QQC2.SpinBox {
        id: size
        from: 6
        to: 40
        editable: true
        onValueModified: r.stageNow()
    }
}
