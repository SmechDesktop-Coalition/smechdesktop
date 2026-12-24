# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
# SmechUI: the shared look of the desktop, the file manager and Settings.  A static QML module, so each application
# carries its own copy and there is no extra package.  Applications add this directory and link smechuiplugin.
qt_add_library(smechui STATIC)
set_source_files_properties(Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(smechui
    URI SmechUI
    VERSION 1.0
    QML_FILES Style.qml SHighlight.qml SSectionLabel.qml SCard.qml SToolButton.qml SMenu.qml SMenuItem.qml SMenuSeparator.qml
)
target_link_libraries(smechui PRIVATE Qt6::Quick)
