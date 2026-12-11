/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz> */
/*
 * smechdesktop-wl-globals: list the Wayland globals the compositor offers to an
 * ordinary (unprivileged) client, and optionally assert on them.
 *
 *   smechdesktop-wl-globals                         print "interface version" lines
 *   smechdesktop-wl-globals --require a,b --forbid c   exit 1 if a/b missing or c present
 *
 * Used by tests/verify.sh to check what KWin really exposes, instead of assuming
 * wlroots protocols.  KWin hides org_kde_plasma_window_management (and a few others)
 * from clients whose .desktop file lacks X-KDE-Wayland-Interfaces, so the taskbar's
 * own desktop file must request it; see winbar-wayland/data/.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-client.h>

#define MAX_GLOBALS 256
static char *names[MAX_GLOBALS];
static unsigned versions[MAX_GLOBALS];
static int count;

static void on_global(void *data, struct wl_registry *reg, uint32_t id, const char *iface, uint32_t ver)
{
    (void)data; (void)reg; (void)id;
    if (count < MAX_GLOBALS) {
        names[count] = strdup(iface);
        versions[count++] = ver;
    }
}

static void on_remove(void *data, struct wl_registry *reg, uint32_t id)
{
    (void)data; (void)reg; (void)id;
}

static const struct wl_registry_listener listener = { on_global, on_remove };

static int has(const char *name)
{
    for (int i = 0; i < count; i++)
        if (strcmp(names[i], name) == 0)
            return 1;
    return 0;
}

/* Check every comma-separated name in list; want=1 means must exist, want=0 must be absent. */
static int check(const char *list, int want)
{
    int bad = 0;
    char *copy = strdup(list);
    for (char *tok = strtok(copy, ","); tok; tok = strtok(NULL, ",")) {
        if (has(tok) != want) {
            fprintf(stderr, "FAIL: %s is %s\n", tok, want ? "missing" : "present");
            bad = 1;
        }
    }
    free(copy);
    return bad;
}

int main(int argc, char **argv)
{
    const char *require = NULL, *forbid = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--require") && i + 1 < argc) require = argv[++i];
        else if (!strcmp(argv[i], "--forbid") && i + 1 < argc) forbid = argv[++i];
        else { fprintf(stderr, "usage: %s [--require a,b] [--forbid c,d]\n", argv[0]); return 2; }
    }

    struct wl_display *display = wl_display_connect(NULL);
    if (!display) {
        fprintf(stderr, "cannot connect to a Wayland display (WAYLAND_DISPLAY=%s)\n",
                getenv("WAYLAND_DISPLAY") ? getenv("WAYLAND_DISPLAY") : "unset");
        return 2;
    }
    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &listener, NULL);
    wl_display_roundtrip(display);

    for (int i = 0; i < count; i++)
        printf("%s %u\n", names[i], versions[i]);

    int bad = 0;
    if (require) bad |= check(require, 1);
    if (forbid) bad |= check(forbid, 0);

    wl_registry_destroy(registry);
    wl_display_disconnect(display);
    return bad;
}
