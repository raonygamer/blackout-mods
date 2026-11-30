# Blackout Enhanced

Build the Blackout Cinematics, Decoders, Symbols, Core, UI, Graphics, Input, Interface, Gameplay, and Development mods together. Each submodule pins a package revision. The host submodule pins the matching Blackout ABI and game layouts.

## Build

Clone with an account that can read the private package repositories.

```sh
git clone --recurse-submodules https://github.com/raonygamer/blackout-enhanced.git
cd blackout-enhanced
```

Put your locally prepared replacement MP4s in `packages/blackout-cinematics/assets/videos/` before configuring if you want them in the bundle. Blackout Decoders uses a pinned Windows FFmpeg shared SDK, or the SDK at `BLACKOUT_FFMPEG_SDK`.

Place the extracted BLACK Xbox executable at `host/assets/default.xbe`. Use the host's Windows LLVM toolchain or its Linux xwin cross-toolchain. Both produce x64 Windows DLLs. The default graphics build requires a build-host DXC executable and the official FidelityFX SDK. The tested FidelityFX revision is 7539ae8b6568ad29ed78a753404351daf3b5cca7.

From a Windows Visual Studio developer prompt with CMake, Ninja and LLVM on PATH:

```bat
cmake --preset windows-release -DBLACK_DXC=C:/tools/dxc/bin/x64/dxc.exe -DBLACK_FSR_SDK=C:/src/FidelityFX-SDK
cmake --build --preset windows-release
cmake --install out/build/windows-release --prefix out/package
```

On Linux, set `XWIN_ROOT` to your xwin splat and put LLVM's Windows link tools on PATH:

```sh
cmake --preset linux-release -DBLACK_DXC=/path/to/dxc -DBLACK_FSR_SDK=/path/to/FidelityFX-SDK
cmake --build --preset linux-release --parallel 4
cmake --install out/build/linux-release --prefix out/package
```

The build directory contains ten `.bmod` archives and `blackout-enhanced@<version>.bpack`. Import the bundle from the native MODS page on a fresh install, or import individual packages. The install step also copies the archives to the install prefix.

Copy `out/package/mods/` beside a matching Blackout `BLACK.exe`. For FSR, place the SDK’s signed `amd_fidelityfx_upscaler_dx12.dll` beside the game executable. All ten packages default to enabled. Manage them in the native MODS menu. Enabling UI automatically enables Core.

For a graphics build without one of the optional backends, pass `-DBLACK_ENABLE_DXR=OFF` or `-DBLACK_ENABLE_FSR=OFF`. After switching aggregate revisions, run `git submodule update --init --recursive` to check out the corresponding package commits.
