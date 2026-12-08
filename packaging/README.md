# Packaging

SmechDesktop is packaged for **Debian and Ubuntu only**. The Debian source package lives in
`../debian/` (the place `dpkg-buildpackage` requires), not in this directory. There are no RPM,
PKGBUILD or `.spkg` files and none are planned.

Targets: Debian forky/sid and Ubuntu 26.04 ("resolute"). Build with `make deb` or
`dpkg-buildpackage -us -uc -b`; it produces two binary packages (both architecture: all):

- `smechdesktop-generic`: the complete desktop without branding.
- `smechdesktop-branded`: the Smech branding (mascot icons, branding file); depends on generic. This is the actual
  SmechDesktop experience.

The taskbar becomes `smechdesktop-winbar` (architecture: any) once it exists.

Before uploading anywhere, `debian/copyright` must pass `licensecheck`, `lrc` and `cme check dpkg-copyright`.
