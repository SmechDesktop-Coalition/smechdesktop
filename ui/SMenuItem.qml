// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls.Basic as B
import org.kde.kirigami as Kirigami

B.MenuItem {
    id: item
    implicitHeight: Style.menuRow
    implicitWidth: 212
    height: visible ? implicitHeight : 0
    leftPadding: 10
    rightPadding: 10
    opacity: enabled ? 1 : 0.4

    contentItem: Text {
        leftPadding: item.checkable ? 18 : 0
        text: item.text
        textFormat: Text.PlainText
        font.pixelSize: Style.fontBody
        color: Kirigami.Theme.textColor
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    indicator: Text {
        x: item.leftPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: item.checkable && item.checked
        text: "\u2713"
        color: Kirigami.Theme.highlightColor
    }
    arrow: Text {
        x: item.width - width - item.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: item.subMenu !== null
        text: "\u203a"
        font.pixelSize: Style.fontBody
        color: Kirigami.Theme.textColor
    }
    background: SHighlight { hovered: item.highlighted }
}
