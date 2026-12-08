# License notes for the Winbar port

This is engineering bookkeeping, not legal advice. Facts were read on 2026-12-08.

## Our code

SmechDesktop's own files are `GPL-3.0-or-later` (SPDX headers in every source file; full text in
`../LICENSES/GPL-3.0-or-later.txt`). A fork or port of Winbar must stay under the license Winbar's files grant (below).

## Upstream Winbar (jmanc3/winbar)

- GitHub reports the license as **GPL-3.0**; `LICENSE.md` is the GPL version 3 text.
- **Not yet verified:** the per-file headers. The GPL-3.0 text alone does not say whether files
  are "only" or "or later". Before copying any file, read its header; if there are none, ask the
  author. A derived work may not be relicensed to "or later" unless upstream allows it.
- The repository also contains `lib/`, `wpa_ctrl/`, `suppressions.txt` and `winbar.zip`.
  `wpa_ctrl/` is most likely hostap code under its own license, and `lib/` may bundle third-party
  code (the build references Tracy). **Audit each directory; do not copy `winbar.zip` (a binary blob).**
- Keep upstream copyright notices and add a clear fork notice with the fork date.

## KWin and KDE protocol files (we do not link KWin)

We talk to KWin only through Wayland protocols and D-Bus, so KWin's license does not attach to our code.
We do compile protocol descriptions into the client:

| File | Source | License (read from the file) |
|---|---|---|
| `wlr-layer-shell-unstable-v1.xml` | KWin 6.6.7 `src/wayland/protocols/` | MIT-style permissive notice, Copyright 2017 Drew DeVault |
| `plasma-window-management.xml` | plasma-wayland-protocols 1.20.0 | LGPL-2.1-or-later |
| KWin's `layershell_v1.cpp` (reference only) | KWin 6.6.7 | LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL |

Keep the copyright and permission notice of each generated header in the tree and in
`debian/copyright`.

## Artwork

| File | Copyright | License |
|---|---|---|
| `branding/smech/icons/hicolor/*/apps/smechdesktop-mascot.png` (Smech mascot, start-button icon) | Smech, 2026. Commissioned from a freelance designer; the platform's Terms of Service assign custom work to the buyer on delivery, and the order lists no restrictions. | **CC-BY-SA-4.0.** Free license, acceptable for Debian main. The designer's confirmation that the work is wholly original is **pending** (see `../branding/smech/icons/README.md`). CC-BY-SA grants no trademark rights. |

CC-BY-SA-4.0 for artwork and GPL-3.0-or-later for code are separate files in one source tree (mere aggregation), so the
copyleft of one does not extend to the other. Adapted copies of the mascot must stay CC-BY-SA-4.0.

## Libraries a Winbar port is likely to link

| Library | License | Compatible with GPL-3.0-or-later |
|---|---|---|
| libwayland-client | MIT | yes |
| cairo | LGPL-2.1 or MPL-1.1 | yes |
| pango | LGPL-2.0-or-later | yes |
| Qt 6 (option B only) | LGPL-3.0 / GPL | yes |
| LayerShellQt (option B only) | LGPL-2.0-or-later | yes |
| libkf6runner (start-menu search) | LGPL-2.0-or-later | yes |

Verify each against the exact version in Debian/Ubuntu (`/usr/share/doc/<pkg>/copyright`) when it is
first linked.

## Packaging

`debian/copyright` must be machine-readable (DEP-5) and must pass `licensecheck`, `lrc` and `cme check dpkg-copyright`.
