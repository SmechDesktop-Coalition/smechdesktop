// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls.Basic as B
import org.kde.kirigami as Kirigami

// A rounded menu card.  Submenus get the same rows through the delegate.
B.Menu {
    id: menu
    padding: 6
    delegate: SMenuItem {}
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    background: Rectangle {
        implicitWidth: 224
        radius: Style.radiusMenu
        color: Kirigami.Theme.backgroundColor
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, Style.borderAlpha)
    }
}
