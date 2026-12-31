atmOS 2
A shell for the TI-84 Plus CE: a sky that follows the time of day, a pointer, a
dock and apps.


INSTALL

1. Send everything in the install folder to the calculator:
     clibs.8xg, atmOS.0.8xv, ATMOS.8xp
2. Run ATMOS (from a jailbreak such as arTIfiCE, or Asm(prgmATMOS) on an older
   OS). If atmOS is already installed, it offers to replace or delete it.
3. atmOS opens when it is done. Later, press apps and choose atmOS.


PLUGINS

Send any of these, then open atmOS. To remove one, delete its AppVar.

  apps     CALC       the calculator. It is not built in: send it to
                      get the Calc icon in the dock.
  menus    MENUS      atmOS's PRGM and Apps menus in TI-OS. Without it those
                      menus stay as TI-OS draws them.
  themes   SUNSET, OCEAN, FOREST
                      pick in Settings, under Colors
  fonts    SANSERIF (Open Sans), FREDOKA, GROTESK (Space Grotesk),
           BUNGEE     pick in Settings, under Font

Other fontlibc font packs work too, up to 18 rows tall. Make your own from a
TTF or OTF with cefont (pip install cefont):
     cefont build MyFont.ttf --name MYFONT -s 12


KEYS

  arrows         move the pointer
  enter, 2nd     click
  1 to 9         on the home screen, open that app
  clear          back; on the home screen, leave


KNOWN ISSUES

- When updating, the installer may say "Almost there": the old copy has been
  removed, so just run ATMOS again.
- atmOS has been reported listed twice in TI-OS menus. Not yet reproduced.
- Calc's theta and fraction bar only show in the built-in font.
- Reinstalling over atmOS resets a chosen theme to the default.
- Tested in an emulator on OS 5.3 only.


LICENSE

GPL-3.0 (LICENSE). Source: https://github.com/XSamuraiCoder/atmOS
Credits are in THIRD_PARTY_NOTICES.txt; the font licenses are beside the fonts.
