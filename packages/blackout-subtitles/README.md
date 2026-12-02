# Subtitles

Adds subtitles for mission dialogue, radio chatter and enemy speech in BLACK. Speaker labels, callsigns and word timing come from the indexed speech pack in this module. The Subtitles page appears under **Options → Interface**. The module imports existing subtitle preferences on first use and saves subsequent changes to its own JSON preferences.

Import the versioned `.bmod` from **Options → Mods**, or install it with the official Blackout Mods collection. The module uses the original HUD text renderer and follows the game clock. The underlying dialogue records cover the speech banks in the US retail executable.

For a translation, contribute a localized `blackout-subtitles/dialogue` resource in the `interface` domain through Runtime’s localization API. Keep the bank path and retail clip ID from `assets/subtitles.en_US.json`. For example, `m00-091` identifies mission 00 clip 91, and `g-0007` identifies shared speech clip 7. A translation file can contain just the clips it translates, in any order. Records without an ID use their array position for compatibility with indexed packs.

Cue and word times are milliseconds from the start of the clip. A cue with text alone displays without timed word highlighting. Omitted speaker labels use the included speaker or callsign. Missing clips use the included track for the selected language, with English as the fallback. Menu labels are ordinary `blackout-subtitles/*` localization keys.

Build the `blackout-subtitles` target from the collection or configure this directory independently with the Blackout Runtime SDK. Code is licensed under GPL-3.0-only. [License](LICENSE)
