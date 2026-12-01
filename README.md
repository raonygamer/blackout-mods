# Blackout Mods

Build native modules for the Blackout recompilation of **BLACK**, individually or together. Each module has its own manifest, CMake target and versioned `.bmod`. The `blackout-mods` target also creates `blackout-mods@<version>.bpack` containing those archives. [Blackout host and build prerequisites](https://github.com/raonygamer/blackout)

## Source layout

| Path | Contents |
| --- | --- |
| `host/` | Pinned Blackout host, SDK and build tools |
| `packages/blackout-{runtime,core,ui,interface,symbols,audio,display,i18n,truetype}/` | Direct submodules shared with the host distribution |
| `packages/blackout-{graphics,input,cinematics,decoders,gameplay,development}/` | Optional module sources maintained in this repository |

The bundled TrueType module exposes shared font registration, layout, measurement and drawing. To include the original typefaces in a local build, set the CMake cache path `BLACKOUT_TRUETYPE_FONT_DIR` to your licensed font inputs.

## Build

Clone recursively to fetch the pinned host and bundled modules. Put the extracted USA `default.xbe` in `host/assets/`. To include replacement cinematics, place your MP4s in `packages/blackout-cinematics/assets/videos/` before configuring.

```sh
git clone --recurse-submodules https://github.com/raonygamer/blackout-mods.git
cd blackout-mods
cmake --preset linux-release
cmake --build out/build/linux-release --target blackout-graphics --parallel 2
cmake --build --preset linux-release --parallel 2
cmake --install out/build/linux-release --prefix out/package
```

The first build command creates just the Graphics package and its build prerequisites. The second builds the complete pack. On Windows use `windows-release` for the preset and build directory. On Linux configure the xwin toolchain as described in the host README. See each module’s README for its asset and dependency requirements.

Import a `.bmod` or the full `.bpack` from **Options → Mods**. For a directory installation, copy `out/package/mods/` beside `BLACK.exe`. Bundles install in `mods/bundled/`. Optional modules install directly under `mods/`.

## License

Blackout project code in this repository is licensed under the GNU General Public License version 3 (GPL-3.0-only). Third-party code and assets retain their respective licenses. [License](LICENSE)
