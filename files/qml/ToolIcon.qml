// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A square toolbar button with a sharp highlight, as on the title bar.
Rectangle {
    id: button
    property string iconName
    property string tip
    property bool checked: false
    signal clicked

    width: 34
    height: 34
    color: mouse.pressed ? Qt.alpha(Kirigami.Theme.textColor, 0.22)
         : mouse.containsMouse && enabled ? Qt.alpha(Kirigami.Theme.textColor, 0.13)
         : checked ? Qt.alpha(Kirigami.Theme.highlightColor, 0.3) : "transparent"
    opacity: enabled ? 1 : 0.35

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
    QQC2.ToolTip.visible: mouse.containsMouse && button.tip !== ""
    QQC2.ToolTip.delay: 600
    QQC2.ToolTip.text: button.tip
}
