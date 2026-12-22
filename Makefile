# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
#   make check            static verification (no KWin needed)
#   make probe            build the Wayland protocol probe
#   make check-runtime    headless KWin start-up test (needs kwin-wayland, libwayland-dev)
#   make install          install to $(DESTDIR)$(PREFIX) (default /usr)
#   make install-branding install the Smech branding (icons + branding.conf) only
#   make deb              build the Debian/Ubuntu packages (needs devscripts/dpkg-dev)
#   make check-packages   inspect the built .deb files (generic has no branding, branded has it)
#   make check-settings-ui  click through the installed settings app in a nested session (needs SmechBar's test harness)

PREFIX     ?= /usr
DESTDIR    ?=
bindir      = $(PREFIX)/bin
libexecdir  = $(PREFIX)/libexec/smechdesktop
sharedir    = $(PREFIX)/share
datadir     = $(sharedir)/smechdesktop

.PHONY: all check probe check-runtime install install-branding uninstall deb check-packages check-settings-ui clean

all: probe

check:
	bash tests/verify.sh static

probe: build/smechdesktop-wl-globals

build/smechdesktop-wl-globals: winbar-wayland/tools/wl-globals.c
	mkdir -p build
	$(CC) -Wall -Wextra -O2 -o $@ $< $$(pkg-config --cflags --libs wayland-client)

check-runtime: probe
	PROBE=build/smechdesktop-wl-globals bash tests/verify.sh runtime

install:
	install -D -m 0755 bin/smechdesktop-session $(DESTDIR)$(bindir)/smechdesktop-session
	for f in libexec/*; do install -D -m 0755 $$f $(DESTDIR)$(libexecdir)/$$(basename $$f); done
	install -D -m 0644 session/smechdesktop.desktop $(DESTDIR)$(sharedir)/wayland-sessions/smechdesktop.desktop
	install -D -m 0644 portals/smechdesktop-portals.conf $(DESTDIR)$(sharedir)/xdg-desktop-portal/smechdesktop-portals.conf
	install -D -m 0644 man/smechdesktop-session.1 $(DESTDIR)$(sharedir)/man/man1/smechdesktop-session.1
	cd config/xdg && find . -type f | while read f; do install -D -m 0644 $$f $(DESTDIR)$(datadir)/xdg/$$f; done
	for f in config/applications/*.desktop; do \
	    install -D -m 0644 /dev/null $(DESTDIR)$(sharedir)/applications/$$(basename $$f); \
	    sed 's#/usr/libexec/smechdesktop#$(libexecdir)#' $$f > $(DESTDIR)$(sharedir)/applications/$$(basename $$f); \
	done

install-branding:
	cd branding/smech/icons && find hicolor -type f \( -name '*.png' -o -name '*.svg' \) | while read f; do install -D -m 0644 $$f $(DESTDIR)$(sharedir)/icons/$$f; done
	install -D -m 0644 branding/smech/xdg/smechdesktop-branding.conf $(DESTDIR)$(datadir)/xdg/smechdesktop-branding.conf
	install -D -m 0644 branding/smech/wallpapers/smechdesktop.png $(DESTDIR)$(sharedir)/smechdesktop/wallpapers/smechdesktop.png
	install -D -m 0644 branding/smech/color-schemes/SmechDesktop.colors $(DESTDIR)$(sharedir)/color-schemes/SmechDesktop.colors
	install -D -m 0644 branding/smech/xdg/kdeglobals $(DESTDIR)$(datadir)/xdg/kdeglobals

uninstall:
	rm -f $(DESTDIR)$(bindir)/smechdesktop-session
	rm -rf $(DESTDIR)$(libexecdir) $(DESTDIR)$(datadir)
	rm -f $(DESTDIR)$(sharedir)/wayland-sessions/smechdesktop.desktop
	rm -f $(DESTDIR)$(sharedir)/xdg-desktop-portal/smechdesktop-portals.conf $(DESTDIR)$(sharedir)/man/man1/smechdesktop-session.1
	rm -f $(DESTDIR)$(sharedir)/applications/smechdesktop-launcher.desktop $(DESTDIR)$(sharedir)/applications/smechdesktop-lock.desktop

deb:
	dpkg-buildpackage -us -uc -b

check-packages:
	bash tests/verify-packages.sh ..

check-settings-ui:
	bash tests/ui-settings.sh

clean:
	rm -rf build
