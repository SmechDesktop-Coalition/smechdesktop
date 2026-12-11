// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

    property var info: systemInfo.sections()

    Item {
        width: page.availableWidth
        implicitHeight: col.implicitHeight + 120

        ColumnLayout {
            id: col
            x: Math.max(28, (parent.width - width) / 2)
            y: 36
            width: Math.min(parent.width - 56, 780)
            spacing: 18

            RowLayout {
                Layout.fillWidth: true
                PageHeader {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 100000
                    title: qsTr("System")
                    subtitle: qsTr("What this computer and this session are made of.")
                }
                QQC2.Button {
                    id: copy
                    Layout.alignment: Qt.AlignTop
                    text: qsTr("Copy details")
                    icon.name: "edit-copy"
                    onClicked: {
                        systemInfo.copyToClipboard()
                        text = qsTr("Copied")
                        reset.restart()
                    }
                    Timer { id: reset; interval: 1800; onTriggered: copy.text = qsTr("Copy details") }
                }
            }

            Repeater {
                model: page.info
                delegate: Card {
                    required property var modelData
                    title: modelData.title
                    Repeater {
                        model: modelData.rows
                        delegate: RowLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 18
                            QQC2.Label {
                                text: modelData.label
                                font.pixelSize: 14
                                color: Kirigami.Theme.disabledTextColor
                                Layout.preferredWidth: 180
                            }
                            // selectable, so a value can be copied on its own
                            QQC2.TextArea {
                                Layout.fillWidth: true
                                text: modelData.value
                                readOnly: true
                                wrapMode: Text.WordWrap
                                font.pixelSize: 14
                                color: Kirigami.Theme.textColor
                                background: null
                                padding: 0
                                selectByMouse: true
                            }
                        }
                    }
                }
            }
        }
    }
}
