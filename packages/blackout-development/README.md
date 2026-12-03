# Blackout Development

Press F6 during gameplay to detach the camera. Use WASD and the mouse to fly, Space and Ctrl to move vertically, and Shift for faster movement. Press F6 again to return to the player. While flying, G spawns the character chosen on the Spawn tab and X freezes or releases the AI. F7 opens the developer menu. Opening it holds the free camera in place.

### Developer menu

Click a tab, press Q or E, or pull a controller trigger to switch.

| Tab | Contents |
| --- | --- |
| Camera | Free camera, flight speed, moving the player to the view |
| Player | Invulnerability, endless ammunition, health, position |
| Enemies | Freeze or blind the AI, remove enemies, and inspect one character: health, target, firing behaviour and state stack. Set its target (you or another AI), move it, move to it |
| Spawn | Characters and pickups in front of the view, and blocking the level's own spawns |
| World | Chessboard arena, mission areas, missions and tools from other mods |

The AI and player tools need the US executable. Characters can only be spawned from types the loaded level has asked for since it loaded, and the game runs at most 16 AI characters, squad included. Spawned copies have no orders and no grenades. **Set target** between two AI characters overrides their choice of target; whether their shots hurt each other is up to the game.

### Chessboard arena

**World → Restart mission as an empty arena** reloads the current mission with its level textures repainted as a chessboard and its character spawns blocked, then you spawn what you want to test. This arena keeps the mission's geometry, collision and navigation. Characters placed by something other than the spawn command still appear; remove them from the Enemies tab. Mission scripts that wait for blocked characters may not progress.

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

### Flat empty map (experimental)

**World → Flat empty map** stops drawing the level, replaces its collision with one 400 m floor at your feet and draws that floor with a level material, so it shows the chessboard. It also blocks the level's spawns and removes the enemies present; spawn your own from the Spawn tab. Props, characters, particles and the sky are still drawn and props still collide. The AI still finds its way by the original map, so it may steer around walls that are gone. Turning it off restores the level. It was built from reading the game's code and has not been checked on screen: if the floor is missing, wrong or the game stops, the log lines starting with `flat arena:` tell how far it got.


## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-development).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-development`. The build writes `blackout-development@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
