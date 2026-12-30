# atmOS 2

A Flash App shell for the TI-84 Plus CE, a remake of atmOS: a gradient sky that follows the time
of day, a pointer, a dock, and four apps.

## Install

1. `make` (CEdev's `cedev-config` on PATH), then `make clibs`.
2. Send `bin/clibs.8xg`, `bin/atmOS.0.8xv` (all `atmOS.*.8xv`) and `bin/ATMOS.8xp`.
3. Run `ATMOS` (from a jailbreak such as arTIfiCE, or `Asm(prgmATMOS)` on an older OS).
4. Press `apps` and choose atmOS.

Running the installer over an installed copy offers to replace it or delete it.

## Use

| Key | Does |
| --- | --- |
| arrows | move the pointer |
| enter, 2nd | click |
| 1 to 4 | on the home screen, open that app |
| clear | back; on the home screen, leave |

The dock stays on the home screen. Inside an app it goes when the pointer leaves it; touch the
bottom edge to bring it back.

- **Files** runs your programs (BASIC, assembly, C, ICE; a letter jumps to names starting with
  it). A program started here comes back to atmOS; one started from TI-OS stays in TI-OS.
- **Calc** is the TI-OS home screen: TI-OS itself works out every answer. `y=` types the fraction
  bar, `math` has to-fraction, to-decimal, absolute value, cube, cube root and factorial,
  `alpha` `3` is theta, and `2nd` `alpha` locks alpha. Storing into variables is not possible.
- **Notes** is one pad, saved as you type.
- **Settings** chooses the colors (following the sun, light, or dark), the clock, and whether
  TI-OS shows atmOS's menus or its own.

After atmOS has run once, TI-OS shows a clock in the status bar, and the PRGM and Apps
menus are drawn in atmOS's style: each item's number, icon, name and size. On
OS 5.5 and later the hooks are also what lets assembly and C programs run from the PRGM menu.

The installer follows TIpy-asm's, ported to C. The flash routines are CE-Programming/app_tools'
(`installer/UPSTREAM.txt`), and the program runner and OS hooks come from atmOS (GPL-3.0, adapted
from CEaShell).

## License

GPL-3.0. Credits are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
