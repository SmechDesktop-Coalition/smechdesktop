# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
cmake_minimum_required(VERSION 3.21)
project(smechdesktop-settings VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 DBus Test)
qt_standard_project_setup(REQUIRES 6.5)
include(GNUInstallDirs)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ui ${CMAKE_CURRENT_BINARY_DIR}/ui)

# The logic (file editor, validation, apply) as a library, so the tests can use it without a window.
add_library(settingscore STATIC src/ConfigFile.cpp src/Backend.cpp src/SystemInfo.cpp src/Catalog.cpp src/DisplayConfig.cpp src/Shortcuts.cpp)
target_include_directories(settingscore PUBLIC src)
target_link_libraries(settingscore PUBLIC Qt6::Core Qt6::Gui Qt6::DBus)

qt_add_executable(smechdesktop-settings src/main.cpp)
set_source_files_properties(data/smechdesktop-settings.svg PROPERTIES QT_RESOURCE_ALIAS qml/smechdesktop-settings.svg)
qt_add_qml_module(smechdesktop-settings
    URI SmechDesktop.Settings
    VERSION 1.0
    RESOURCES
        data/smechdesktop-settings.svg
    QML_FILES
        qml/Main.qml
        qml/Card.qml
        qml/SettingRow.qml
        qml/SettingSwitch.qml
        qml/SettingText.qml
        qml/SettingColor.qml
        qml/SettingCombo.qml
        qml/SettingSpin.qml
        qml/PageHeader.qml
        qml/TaskbarPage.qml
        qml/AppearancePage.qml
        qml/WindowsPage.qml
        qml/SystemPage.qml
        qml/FontsPage.qml
        qml/InputPage.qml
        qml/ApplicationsPage.qml
        qml/SessionPage.qml
        qml/DisplayPage.qml
        qml/ShortcutsPage.qml
        qml/SettingFont.qml
        qml/SettingApp.qml
        qml/StartupRow.qml
)
target_link_libraries(smechdesktop-settings PRIVATE smechuiplugin settingscore Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2)

install(TARGETS smechdesktop-settings RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/smechdesktop-settings.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/smechdesktop-settings.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES data/smechdesktop-settings.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

enable_testing()
qt_add_executable(tst_settings tests/tst_settings.cpp)
target_link_libraries(tst_settings PRIVATE settingscore Qt6::Test)
add_test(NAME settings-logic COMMAND tst_settings)
qt_add_executable(tst_display tests/tst_display.cpp)
target_link_libraries(tst_display PRIVATE settingscore Qt6::Test)
add_test(NAME display-logic COMMAND tst_display)
qt_add_executable(tst_shortcuts tests/tst_shortcuts.cpp)
target_link_libraries(tst_shortcuts PRIVATE settingscore Qt6::Test)
add_test(NAME shortcuts-logic COMMAND tst_shortcuts)
# The window must load: every QML file parses, every import resolves.  No display is needed.
add_test(NAME qml-loads COMMAND smechdesktop-settings --self-test)
set_tests_properties(qml-loads PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-config")
