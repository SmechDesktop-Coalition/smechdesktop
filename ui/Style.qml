// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
pragma Singleton
import QtQuick

// Shapes, type and motion.  Colors come from the KDE color scheme (Kirigami.Theme), which the branding sets.
// Surfaces (cards, menus) are rounded; highlights are sharp, as on the title bar.
QtObject {
    readonly property int radiusCard: 14
    readonly property int radiusMenu: 10
    readonly property int radiusHighlight: 0

    readonly property int fontCaption: 11
    readonly property int fontSmall: 12
    readonly property int fontBody: 14

    readonly property int menuRow: 32
    readonly property int button: 34
    readonly property int quick: 120

    readonly property real selectedAlpha: 0.32
    readonly property real hoverAlpha: 0.09
    readonly property real pressedAlpha: 0.2
    readonly property real borderAlpha: 0.1
}
