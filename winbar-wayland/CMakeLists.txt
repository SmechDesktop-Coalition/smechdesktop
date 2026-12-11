# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
cmake_minimum_required(VERSION 3.22)
project(smechdesktop-winbar-wayland VERSION 0.1.0 LANGUAGES C CXX)

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_CLIENT REQUIRED IMPORTED_TARGET wayland-client)

# Phase 1 tool: protocol probe (also used by tests/verify.sh).
add_executable(smechdesktop-wl-globals tools/wl-globals.c)
target_link_libraries(smechdesktop-wl-globals PRIVATE PkgConfig::WAYLAND_CLIENT)
install(TARGETS smechdesktop-wl-globals RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/smechdesktop)

# The taskbar itself is not written yet (see PLAN.md, phases 2 and later).  When it
# exists it is added here as the target smechdesktop-winbar and installed together
# with data/smechdesktop-winbar.desktop, whose X-KDE-Wayland-Interfaces line is what
# lets KWin hand it org_kde_plasma_window_management.
# The start-button icon is configurable: key StartIcon in smechdesktop-branding.conf, default "start-here".
# Branded installs (package smechdesktop-branded) set it to the Smech mascot; see ../branding/.

option(SMECHDESKTOP_BUILD_WINBAR "Build the Wayland taskbar (not implemented yet)" OFF)
if(SMECHDESKTOP_BUILD_WINBAR)
    message(FATAL_ERROR "The taskbar is not implemented yet: see winbar-wayland/PLAN.md")
endif()
