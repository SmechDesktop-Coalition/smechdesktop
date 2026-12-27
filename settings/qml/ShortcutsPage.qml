// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: page

    property var entries: []
    property var capturing: null   // the id being typed
    property string error: ""

    function refresh() { entries = shortcuts.list() }
    function done(message) { error = message; capturing = null; refresh() }
    onVisibleChanged: if (visible) refresh(); else capturing = null

    Item {
        id: catcher
        Keys.onPressed: event => {
            if (!page.capturing) return
            event.accepted = true
            if (event.key === Qt.Key_Escape) page.capturing = null
            else if (event.key === Qt.Key_Backspace && !event.modifiers) page.done(shortcuts.assign(page.capturing, 0))
            else {
                var code = shortcuts.code(event.key, event.modifiers)
                if (code) page.done(shortcuts.assign(page.capturing, code))
            }
        }
    }

    ListView {
        anchors.fill: parent
        anchors.margins: 28
        clip: true
        spacing: 6
        model: page.entries
        boundsBehavior: Flickable.StopAtBounds
        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
        header: ColumnLayout {
            width: Math.min(ListView.view.width, 780)
            PageHeader {
                Layout.fillWidth: true
                title: qsTr("Shortcuts")
                subtitle: qsTr("Click a shortcut and press the new keys. Changes apply at once.")
            }
            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                font.pixelSize: 12
                color: page.error !== "" ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.disabledTextColor
                text: page.error !== "" ? page.error
                    : page.entries.length === 0 ? qsTr("The shortcut service is not running. Shortcuts can be changed inside a SmechDesktop session.")
                    : qsTr("Escape cancels, Backspace removes the shortcut. Keys already in use run their action instead: remove them there first.")
                Layout.bottomMargin: 8
            }
        }
        delegate: RowLayout {
            id: row
            required property var modelData
            readonly property bool active: page.capturing !== null && page.capturing.join("/") === modelData.id.join("/")
            width: Math.min(ListView.view.width, 780)
            SettingRow {
                label: row.modelData.name
                description: row.modelData.group
                QQC2.Button {
                    Layout.preferredWidth: 200
                    text: row.active ? qsTr("Press keys...") : row.modelData.keys !== "" ? row.modelData.keys : qsTr("None")
                    highlighted: row.active
                    onClicked: { page.error = ""; page.capturing = row.modelData.id; catcher.forceActiveFocus() }
                }
                QQC2.Button {
                    text: qsTr("Default")
                    onClicked: page.done(shortcuts.restoreDefault(row.modelData.id))
                }
            }
        }
    }
}
