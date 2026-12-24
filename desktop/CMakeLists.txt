# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
cmake_minimum_required(VERSION 3.21)
project(smechdesktop-desktop VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 DBus Test)
find_package(LayerShellQt REQUIRED)
qt_standard_project_setup(REQUIRES 6.5)
include(GNUInstallDirs)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ui ${CMAKE_CURRENT_BINARY_DIR}/ui)

set(SETTINGS_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../settings/src)
add_library(desktopcore STATIC src/DesktopBackend.cpp src/DesktopModel.cpp ${SETTINGS_SRC}/ConfigFile.cpp)
target_include_directories(desktopcore PUBLIC src ${SETTINGS_SRC})
target_link_libraries(desktopcore PUBLIC Qt6::Core Qt6::Gui)

qt_add_executable(smechdesktop-desktop src/main.cpp)
qt_add_qml_module(smechdesktop-desktop URI SmechDesktop.Desktop VERSION 1.0 QML_FILES qml/Desktop.qml qml/DesktopIcons.qml)
target_link_libraries(smechdesktop-desktop PRIVATE smechuiplugin desktopcore Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus
                      LayerShellQt::Interface)

install(TARGETS smechdesktop-desktop RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/smechdesktop-desktop.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)

enable_testing()
qt_add_executable(tst_desktop tests/tst_desktop.cpp)
target_link_libraries(tst_desktop PRIVATE desktopcore Qt6::Test)
add_test(NAME desktop-logic COMMAND tst_desktop)
qt_add_executable(tst_icons tests/tst_icons.cpp)
target_link_libraries(tst_icons PRIVATE desktopcore Qt6::Test)
add_test(NAME desktop-icons COMMAND tst_icons)
add_test(NAME desktop-qml-loads COMMAND smechdesktop-desktop --self-test)
set_tests_properties(desktop-logic desktop-icons desktop-qml-loads PROPERTIES ENVIRONMENT
                     "QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-config")
