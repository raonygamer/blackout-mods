# Blackout Development

Press F6 during gameplay to detach the camera. Use WASD and the mouse to fly, Space and Ctrl to move vertically, and Shift for faster movement. Press F6 again to return to the player. F7 opens the developer panel for flight speed, pickups and mission selection. Opening the panel holds the free camera in place.


## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-development).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-development`. The build writes `blackout-development@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
