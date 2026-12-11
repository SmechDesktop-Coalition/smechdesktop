# Branding

Everything that makes the desktop look like a Smech product lives here and is installed **only** by the
`smechdesktop-branded` package. The unbranded desktop (`smechdesktop-generic`) contains none of it.

```
branding/smech/xdg/smechdesktop-branding.conf   StartIcon, BackgroundColor (and Wallpaper, when there is art)
branding/smech/icons/hicolor/*/apps/            the Smech mascot (CC-BY-SA-4.0, see icons/README.md)
```

Components read branding values through `libexec/smechdesktop-brand KEY [DEFAULT]`, which looks for
`smechdesktop-branding.conf` in `$XDG_CONFIG_HOME` and `$XDG_CONFIG_DIRS` and prints the default when no branding is
installed. The session puts `/usr/share/smechdesktop/xdg` on `XDG_CONFIG_DIRS`, so installing the branding package is the
whole switch: no code path differs between generic and branded.

To make another brand, add `branding/<name>/` with its own `branding.conf` and artwork and a package that installs it
to `/usr/share/smechdesktop/xdg/smechdesktop-branding.conf`. Only one branding package may be installed at a time
(they would ship the same path).

## Look (added 0.1.3)

```
branding/smech/wallpapers/smechdesktop.png        generated wallpaper with the mascot as a faint watermark (CC-BY-SA-4.0)
branding/smech/color-schemes/SmechDesktop.colors  KDE color scheme: KWin title bars and Qt apps follow it
branding/smech/xdg/kdeglobals                     selects that scheme
```

The palette keys in `smechdesktop-branding.conf` (BackgroundColor, SurfaceColor, AccentColor, TextColor) are read by
`smechdesktop-launcher` (fuzzel) and `smechdesktop-notifications` (mako); the generic desktop gets neutral grays.

`SmechDesktop.colors` was derived from Breeze Dark (kde-style-breeze-data). It keeps Breeze's own header, so it is
LGPL-2.0-or-later (not GPL-3.0-or-later like the rest of this directory), with the original authors credited and a
copyright line for the color changes. This is recorded in `debian/copyright` and `LICENSES/LGPL-2.0-or-later.txt`.
