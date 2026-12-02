# Blackout Gameplay

The mission loadout screen opens with Continue selected below the loadout options. On Black Ops, or on any available mission difficulty after earning the campaign-wide M16A2, you can switch the rifle on or off. Gameplay remembers the last choice in its JSON preferences.

## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-gameplay).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-gameplay`. The build writes `blackout-gameplay@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
