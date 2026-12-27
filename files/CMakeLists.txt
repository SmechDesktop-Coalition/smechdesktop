# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
cmake_minimum_required(VERSION 3.21)
project(smechdesktop-files VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2 Test)
find_package(KF6KIO REQUIRED)
qt_standard_project_setup(REQUIRES 6.5)
include(GNUInstallDirs)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../ui ${CMAKE_CURRENT_BINARY_DIR}/ui)

add_library(filescore STATIC src/FilesModel.cpp)
target_include_directories(filescore PUBLIC src)
target_link_libraries(filescore PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets KF6::KIOCore KF6::KIOGui KF6::KIOWidgets KF6::KIOFileWidgets)

qt_add_executable(smechdesktop-files src/main.cpp)
qt_add_qml_module(smechdesktop-files URI SmechDesktop.Files VERSION 1.0 QML_FILES qml/Main.qml)
target_link_libraries(smechdesktop-files PRIVATE smechuiplugin filescore Qt6::Qml Qt6::Quick Qt6::QuickControls2)

install(TARGETS smechdesktop-files RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/smechdesktop-files.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES data/org.smechdesktop.Files.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

enable_testing()
qt_add_executable(tst_files tests/tst_files.cpp)
target_link_libraries(tst_files PRIVATE filescore Qt6::Test)
add_test(NAME files-logic COMMAND tst_files)
add_test(NAME files-qml-loads COMMAND smechdesktop-files --self-test)
# A throwaway home, so that the Trash used by the tests is never the real one.
set_tests_properties(files-logic files-qml-loads PROPERTIES ENVIRONMENT
  "QT_QPA_PLATFORM=offscreen;HOME=${CMAKE_BINARY_DIR}/test-home;XDG_DATA_HOME=${CMAKE_BINARY_DIR}/test-home/data;XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-home/config;XDG_CACHE_HOME=${CMAKE_BINARY_DIR}/test-home/cache")
