// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls.Basic as B
import org.kde.kirigami as Kirigami

// A square toolbar button with an icon.
SHighlight {
    id: button
    property string iconName
    property string tip
    property bool checked: false
    signal clicked

    width: Style.button
    height: Style.button
    selected: checked
    hovered: mouse.containsMouse && enabled
    pressed: mouse.pressed
    opacity: enabled ? 1 : 0.35
    Accessible.role: Accessible.Button
    Accessible.name: tip

    Kirigami.Icon {
        anchors.centerIn: parent
        width: 18
        height: 18
        source: button.iconName
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
    B.ToolTip.visible: mouse.containsMouse && button.tip !== ""
    B.ToolTip.delay: 600
    B.ToolTip.text: button.tip
}
