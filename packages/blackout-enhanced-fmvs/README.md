# Enhanced FMVs

Enhanced FMVs registers each MP4 in `assets/videos/` with the Blackout Runtime cinematic service. For example, `AK_n.mp4` replaces the original `AK_n.xmv`. Run `git lfs pull` in the collection checkout to download the 17 movies before building. Packaging preserves their encoding and audio.

Build the `blackout-enhanced-fmvs` target and import its versioned `.bmod` from the Mods menu. Runtime plays the original XMV when a replacement is unavailable.

## License

Blackout project code is licensed under GPL-3.0-only. Video assets retain their respective rights. [License](LICENSE) · [Movie asset notice](assets/videos/FMV_NOTICE.md)
