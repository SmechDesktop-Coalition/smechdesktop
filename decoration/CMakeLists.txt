# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
cmake_minimum_required(VERSION 3.21)
project(smechdesktop-decoration VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui)
find_package(KF6CoreAddons REQUIRED)
find_package(KDecoration3 REQUIRED)
include(GNUInstallDirs)

add_library(org.smechdesktop.decoration MODULE src/smechdecoration.cpp)
set_target_properties(org.smechdesktop.decoration PROPERTIES PREFIX "")
target_link_libraries(org.smechdesktop.decoration PRIVATE Qt6::Core Qt6::Gui KF6::CoreAddons KDecoration3::KDecoration)

install(TARGETS org.smechdesktop.decoration DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/plugins/org.kde.kdecoration3)
