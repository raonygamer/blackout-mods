# Blackout Development

Press F6 during gameplay to detach the camera. Use WASD and the mouse to fly, Space and Ctrl to move vertically, and Shift for faster movement. Press F6 again to return to the player. F7 opens the developer panel for flight speed, pickups and mission selection. Opening the panel holds the free camera in place.

### Frame capture

F3 also writes the sampled guest registers and potential return addresses to the game log. Disabling Development releases its capture shortcut.

Set `XBE_CAPTURE_DIR` to an output directory, then press F3 to capture one rendered frame. A relative directory is resolved beside the game executable. For a repeatable capture, set `BLACK_CAPTURE_FRAME` to the desired presentation number. Each capture writes a draw and resource report, the translated shaders used in that frame, and BMP images of its render targets. Readback can briefly pause rendering during capture.

### Area tools

Open **F7 → Mission area** during gameplay. The list comes from the current mission. It marks the current unit and any other loaded unit. The footer shows the player's unit and world coordinates.

| Action | Effect |
| --- | --- |
| Load area | Streams an area without moving the player. BLACK uses two alternating streaming banks. An area can replace the inactive bank when its preceding request has finished. |
| Unload area | Releases a loaded, inactive area. The active player area and units with active mission objects are protected. |
| Teleport to area start | Moves the player to a resident area's authored spawn point, retaining the current run. Mission scripts still control progression. |
| Load and travel to area | Starts the selected unit through a mission transition, including units that use the player's current bank. This discards unsaved progress. |

When normal gameplay needs its next unit, the development mod hands the streaming bank back to the mission.

### Using area tools from a mod

Declare a dependency on `blackout-development` version `^1.6.0`. Acquire the service during gameplay. A snapshot uses one-based unit numbers. A count of zero means area tools are unavailable. Requests are queued for the game thread. Inspect again to observe residency or a completed mission transition.

```cpp
blackout::ServiceRef<blackout::DevelopmentAreas> areas(api, blackout::DevelopmentAreasService);
if (areas)
{
    const auto unit = areas->inspect(2);
    if (unit.CanLoad)
        areas->request(blackout::AreaAction::Load, unit.Inspected, unit.Revision);
}
```

Include `<blackout/DevelopmentAreas.hpp>` and `<blackout/ServiceRef.hpp>`. Use the snapshot's availability flags for unload, teleport and travel in the same way. A stale revision or a pending request makes the operation return false.

## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-development).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-development`. The build writes `blackout-development@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
