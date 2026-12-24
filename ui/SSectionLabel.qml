// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import org.kde.kirigami as Kirigami

// The small capital heading above a group.
Text {
    property string title
    text: title.toUpperCase()
    textFormat: Text.PlainText
    font.pixelSize: Style.fontCaption
    font.weight: Font.DemiBold
    font.letterSpacing: 1.2
    color: Kirigami.Theme.highlightColor
}
