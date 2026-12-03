# Blackout Gameplay

The mission loadout screen opens with Continue selected below the loadout options. On Black Ops, or on any available mission difficulty after earning the campaign-wide M16A2, you can switch the rifle on or off. Gameplay remembers the last choice in its JSON preferences.

## Realistic round speeds

**Options → MOD SETTINGS → GAMEPLAY → REALISTIC ROUND SPEEDS** is off by default. Switched on, your bullets and enemy bullets travel at the muzzle velocity of the weapon that fired them instead of the game's 144 m/s (288 m/s for your sniper rifle). It applies to the next shot, with no restart. Damage is unchanged.

| Weapon | Code | m/s |
| --- | --- | --- |
| DC3 Elite (fictional, between a Beretta 92FS and a Desert Eagle) | `BG1_PST` | 425 |
| Glock 17 | `BG1_GK1` | 375 |
| .357 Magnum | `BG1_MGN` | 440 |
| SPAS-12 | `BG1_SHG` | 400 |
| Remington 870 | `BG1_RM1` | 400 |
| Uzi | `BG1_SMG` | 400 |
| MAC-10 | `BG1_SM3` | 366 |
| MP5 | `BG1_MP1` | 400 |
| P90 | `BG1_P90` | 715 |
| G36C | `BG1_ASR` | 722 |
| AK-47 | `BG1_AK1` | 715 |
| M16A2, silver M16A2 | `BG1_M16`, `BG1_BNS` | 948 |
| M249 | `BG1_HVY` | 915 |
| Walther WA2000, .300 Winchester Magnum | `BG1_SNR` | 910 |

These are approximate figures for each gun's usual ammunition. Rockets and grenades keep the game's speeds. Enemy hits within 20 m still land at once, as in the original game; at these speeds the real flight time there is under 0.06 s.

## Building the package

The maintained source for this optional module is in [Blackout Mods](https://github.com/raonygamer/blackout-mods/tree/main/packages/blackout-gameplay).

From a configured [blackout-mods](https://github.com/raonygamer/blackout-mods) checkout, build just this module with `cmake --build out/build/linux-release --target blackout-gameplay`. The build writes `blackout-gameplay@<version>.bmod` in the build directory. Import the archive from **Options → Mods**.
