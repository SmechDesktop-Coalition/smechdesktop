// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A label with an optional description on the left and the control on the right.
RowLayout {
    id: row
    property string label
    property string description
    property string error
    default property alias control: slot.data

    Layout.fillWidth: true
    spacing: 18

    ColumnLayout {
        Layout.fillWidth: true
        // A column's maximum width comes from its children; without a long description it would not stretch and the
        // control would sit next to the label instead of at the right edge.
        Layout.maximumWidth: 100000
        Layout.alignment: Qt.AlignVCenter
        spacing: 3
        QQC2.Label {
            text: row.label
            font.pixelSize: 14
            color: Kirigami.Theme.textColor
        }
        QQC2.Label {
            visible: row.description.length > 0
            text: row.description
            font.pixelSize: 12
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
            color: Kirigami.Theme.disabledTextColor
        }
        QQC2.Label {
            visible: row.error.length > 0
            text: row.error
            font.pixelSize: 12
            Layout.fillWidth: true
            color: Kirigami.Theme.negativeTextColor
        }
    }
    RowLayout {
        id: slot
        Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
        spacing: 10
    }
}
