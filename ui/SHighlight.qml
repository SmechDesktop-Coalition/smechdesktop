// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import org.kde.kirigami as Kirigami

// The state of a clickable or selectable area.
Rectangle {
    property bool selected: false
    property bool hovered: false
    property bool pressed: false

    radius: Style.radiusHighlight
    color: pressed ? Qt.alpha(Kirigami.Theme.textColor, Style.pressedAlpha)
         : selected ? Qt.alpha(Kirigami.Theme.highlightColor, Style.selectedAlpha)
         : hovered ? Qt.alpha(Kirigami.Theme.textColor, Style.hoverAlpha) : "transparent"
}
