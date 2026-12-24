// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Rectangle {
    id: card
    property string title
    default property alias content: body.data

    Layout.fillWidth: true
    implicitHeight: inner.implicitHeight + 36
    radius: Style.radiusCard
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false
    color: Kirigami.Theme.backgroundColor
    border.width: 1
    border.color: Qt.alpha(Kirigami.Theme.textColor, Style.borderAlpha)

    ColumnLayout {
        id: inner
        anchors.fill: parent
        anchors.margins: 18
        spacing: 14
        SSectionLabel { visible: card.title.length > 0; title: card.title }
        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: 16
        }
    }
}
