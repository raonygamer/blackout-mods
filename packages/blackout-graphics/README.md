# Blackout Graphics

This optional module adds the Graphics page under Options → Display. MSAA controls scene sample count and SMAA smooths scene edges. Enable AA UI to include menus and the HUD. AA UI defaults to off. Texture filtering controls sampling on surfaces viewed at an angle. Graphics 1.4 uses Runtime 2.7’s guest probe service to adjust draw distance and reload blur during gameplay. The baseline renderer runs independently of this package.

## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-graphics).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-graphics`. The build writes `blackout-graphics@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
