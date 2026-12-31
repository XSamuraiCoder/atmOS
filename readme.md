# atmOS 2

A Flash App shell for the TI-84 Plus CE, a remake of atmOS: a gradient sky that follows the time
of day, a pointer, a dock, and three apps.

![Opening Files, Calc and Notes from the dock](screenshots/tour.png)

| Themes | Fonts | TI-OS menus |
| --- | --- | --- |
| ![Switching themes](screenshots/themes.png) | ![Switching fonts](screenshots/fontpick.png) | ![The Apps menu](screenshots/tios-apps.png) |

| Sunset | Ocean | Forest |
| --- | --- | --- |
| ![Sunset theme](screenshots/theme-sunset.png) | ![Ocean theme](screenshots/theme-ocean.png) | ![Forest theme](screenshots/theme-forest.png) |

## Install

Download `atmOS2.zip` from the releases and follow its `readme.txt`. To build it yourself
(`make release` writes `bin/atmOS2.zip`; CI does the same on every push):

1. `make` (CEdev's `cedev-config` on PATH), then `make clibs`.
2. Send `bin/clibs.8xg`, `bin/atmOS.0.8xv` (all `atmOS.*.8xv`) and `bin/ATMOS.8xp`.
3. Run `ATMOS` (from a jailbreak such as arTIfiCE, or `Asm(prgmATMOS)` on an older OS).
4. atmOS opens when it is done. Later, press `apps` and choose atmOS.

Running the installer over an installed copy offers to replace it or delete it.

## Use

| Key | Does |
| --- | --- |
| arrows | move the pointer |
| enter, 2nd | click |
| 1 to 9 | on the home screen, open that app |
| clear | back; on the home screen, leave |

The dock stays on the home screen. Inside an app it goes when the pointer leaves it; touch the
bottom edge to bring it back. An app is a window; its red button closes it.

- **Files** has three tabs (click one, or press `y=`, `window` or `zoom`): your programs (BASIC,
  assembly, C, ICE), AppVars and Apps. A program or App runs when you pick it; an AppVar shows its
  size, where it is stored and its first bytes. A letter jumps to names starting with it. A program
  started here comes back to atmOS; one started from TI-OS stays in TI-OS. An App does not come back.
- **Calc** (an app plugin, `plugins/apps/calc.c`: send `CALC.8xv`) is the TI-OS home screen: TI-OS itself works out every answer. `y=` types the fraction
  bar, `math` has to-fraction, to-decimal, absolute value, cube, cube root and factorial,
  `alpha` `3` is theta, and `2nd` `alpha` locks alpha. Storing into variables is not possible.
- **Notes** is one pad, saved as you type.
- **Settings** chooses the colors (following the sun, light, dark, or a theme), the font, the
  clock, and, with the menu plugin, whether TI-OS shows atmOS's menus or its own. Click a line for its choices.

After atmOS has run once, TI-OS shows a clock in the status bar. With the menu plugin (`MENUS.8xv`),
the PRGM and Apps menus are also drawn in atmOS's style: the whole menu sits on atmOS's dark window color, and each item
has its number, icon, name and size. On
OS 5.5 and later the hooks are also what lets assembly and C programs run from the PRGM menu.

The installer follows TIpy-asm's, ported to C. The flash routines are CE-Programming/app_tools'
(`installer/UPSTREAM.txt`), and the program runner and OS hooks come from atmOS (GPL-3.0, adapted
from CEaShell).

## Plugins

A plugin is an AppVar. Send it, then run atmOS once; delete it to remove it. `make plugins` builds
these into `bin/plugins/`: the Calc app, the TI-OS menus, the Sunset, Ocean and Forest themes, and atmOS 1's four
fonts (Open Sans as `SANSERIF`, Fredoka, Space Grotesk as `GROTESK`, Bungee).

A plugin begins `ATP`, a kind letter, and a 9 byte name; up to four of each kind are used, and six font packs.

| Kind | After the name | Example |
| --- | --- | --- |
| `T` theme | 10 RGB colors; picked in Settings under Colors | `plugins/themes/sunset.s` |
| `A` app | code loaded at `0xD30100`, in free RAM; gets a table of drawing calls (`src/atmos_plugin.h`) | `plugins/apps/calc.c` |
| `M` menus | code linked to run at `0xD0EA1F` (saveSScreen) while the PRGM or Apps menu is up; the AppVar must be named `MENUS` | `plugins/menus/` |
| `H` hook | position-independent code, run whenever TI-OS polls for a key | |

Fonts are ordinary `fontlibc` font packs (`FONTPACK` AppVars), picked in Settings under Font. Make
one from a TTF or OTF with [cefont](https://github.com/XSamuraiCoder/cefont):
`cefont build MyFont.ttf --name MYFONT -s 12`. From each pack atmOS uses the tallest font of 18
rows or fewer. `make -C plugins fonts` remakes the four that come with it. Calc's theta and fraction bar are only in
the built-in font.

An app plugin cannot call the CE libraries directly. A hook gets `a` and `b` as TI-OS passes them
to a GetCSC hook, may change any register but `iy` and `sp`, and keeps running after atmOS closes,
so a broken one can crash the calculator.

## Layout

| Folder | Holds |
| --- | --- |
| `src/`, `installer/` | the app and its installer |
| `plugins/` | `apps/`, `menus/`, `themes/` and `fonts/`, and how they are built |
| `build/` | the release's `readme.txt` and packer, the app icon, and the asset generators |
| `screenshots/` | the pictures above |

## License

GPL-3.0. Credits are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
