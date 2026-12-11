// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    property string title
    property string subtitle
    spacing: 2
    QQC2.Label {
        text: parent.title
        font.pixelSize: 28
        font.weight: Font.DemiBold
        color: Kirigami.Theme.textColor
    }
    QQC2.Label {
        text: parent.subtitle
        font.pixelSize: 14
        color: Kirigami.Theme.disabledTextColor
        Layout.bottomMargin: 6
    }
}
