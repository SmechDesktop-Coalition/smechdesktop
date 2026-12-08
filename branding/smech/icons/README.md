# Smech mascot icon

`hicolor/<size>x<size>/apps/smechdesktop-mascot.png` (16, 22, 24, 32, 48, 64, 96, 128, 256, 512 px) is the
icon of the Winbar **start button** in the branded desktop (the leftmost button of the taskbar; see `../../../winbar-wayland/PLAN.md` section 5).
The icon theme name is `smechdesktop-mascot`.

- Source: a 512x512 transparent PNG of the mascot (SHA-256
  `8F79D40993472A732BF6FA3437F0F1C8387B1430DB88B2BDAA078A36F2969C77`).
- Every size was produced from that one file by high-quality bicubic downscaling. The two smallest sizes
  (16 and 22 px) are plain downscales; a hand-simplified small version would read better.

## License

Copyright 2026 Smech. Licensed under **Creative Commons Attribution-ShareAlike 4.0 International
(CC-BY-SA-4.0)**. You may share and adapt the mascot if you credit "Smech" and release your adaptations
under the same license. The license grants no trademark rights: the name "Smech" is not licensed for use.

How the copyright was obtained: the mascot was commissioned from a freelance designer in 2026. The platform's
Terms of Service (section 10) assign the copyright of custom work to the buyer on delivery and payment, and the
order lists no restrictions.

**Still pending:** the designer's written confirmation that the design is entirely original (no third-party
stock or generated parts). If any part turns out not to be original, that part is not covered by this license
and must be redrawn. The designer's name and the order number are kept in private records, not in this repository.

The icons are installed by the `smechdesktop-branded` package, not by the unbranded `smechdesktop-generic`.
CC-BY-SA-4.0 is a free license, so they can go into Debian main. Ubuntu's `base-files` does not ship the CC-BY-SA
text, so `debian/copyright` carries the full license text.
