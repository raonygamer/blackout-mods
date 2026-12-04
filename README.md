# Blackout Mods

Build native modules for the Blackout recompilation of **BLACK**, individually or together. Each module has its own manifest, CMake target and versioned `.bmod`. The `blackout-mods` target also creates `blackout-mods@<version>.bpack` containing those archives. [Blackout host and build prerequisites](https://github.com/raonygamer/blackout-legacy)

## Packages

| Module | Contents |
| --- | --- |
| Graphics | MSAA, SMAA, filtering, draw distance and reload blur |
| Gameplay | Black Ops mission options, M16A2 availability and realistic round speeds |
| Development | Free camera, tabbed developer menu, AI spawning and control, chessboard arena and mission tools |
| Subtitles | Dialogue, radio and enemy speech with timed word highlighting |
| Enhanced FMVs | 17 high-resolution replacement movies |
| Upscalers | AMD FSR 2, 3 and 4 upscaling, anti-aliasing and FSR 3 frame generation, set under DISPLAY > MONITOR |
| Texture Upscaler | Real-ESRGAN texture upscaling on your graphics card, from a button in the game |
| Ray Tracing | Hardware ray tracing, in development: ambient occlusion of the level with its own denoiser, and debug views |

Each module is an ordinary directory under `packages/`. The checkout pins the public SDK and packaging tools in the `packages/blackout-runtime/` submodule. Building optional modules requires CMake 3.25+, Python 3, a C++23 compiler and the Windows x64 SDK. On Linux the cross-build uses LLVM and an xwin SDK with `XWIN_ROOT` set. [Toolchain setup](https://github.com/raonygamer/blackout-legacy#building)

## Write your own

Run `python packages/blackout-runtime/tools/new_mod.py my-mod` for a new project with a saved options page, or start from the [guide](https://github.com/raonygamer/blackout-legacy/tree/main/docs/modding/getting-started.md). Enhanced FMVs is the smallest module here and Gameplay the smallest one that changes the game.

## Build

```sh
git -c url.https://github.com/.insteadOf=git@github.com: clone --recurse-submodules https://github.com/raonygamer/blackout-mods.git
cd blackout-mods
cmake --preset linux-release
cmake --build out/build/linux-release --target blackout-graphics --parallel 2
```

The `-c url...` setting fetches over HTTPS the nested sources that name SSH addresses. Configuring the collection also needs the [Texture Upscaler's tools](packages/blackout-texture-upscaler/README.md#build) and the shader compiler for [Ray Tracing](packages/blackout-rt/README.md#building).

To build Graphics in isolation, configure `packages/blackout-graphics` as the CMake source directory. Supply `-DCMAKE_TOOLCHAIN_FILE="$PWD/packages/blackout-runtime/cmake/toolchains/xwin.cmake"` when cross-compiling from Linux. Each module finds the pinned SDK beside its directory. Set `BLACKOUT_RUNTIME_SOURCE` to use another SDK checkout.

To build the full collection, install Git LFS and run `git lfs pull` to fetch the enhanced movies, then run `cmake --build --preset linux-release --parallel 2`. On Windows use the `windows-release` preset.

Import a module’s `<id>@<version>.bmod` or the collection’s `blackout-mods@<version>.bpack` from **Options → Mods → Import**. The collection uses the Runtime supplied with Blackout.

## License

Blackout project code in this repository is licensed under the GNU General Public License version 3 (GPL-3.0-only). Third-party code and assets retain their respective licenses. [License](LICENSE)
