# Upscalers

AMD FSR upscaling and anti-aliasing for BLACK. Settings are under **Options > DISPLAY > MONITOR**. Needs Runtime 2.27.0 and a host that offers the upscaler service.

UPSCALER chooses the upscaler. While that row is focused, X on a controller or F on a keyboard opens its settings, QUALITY and SHARPNESS.

| Setting | Meaning |
| --- | --- |
| UPSCALER | OFF (default), AUTO (the version AMD's library picks for the graphics card), or one of FSR 4, FSR 3 and FSR 2. Versions the library does not offer on this card are skipped |
| QUALITY | How large the world is drawn before it is upscaled: NATIVE AA (full size, anti-aliasing only), QUALITY (default, 1/1.5 of the window per axis), BALANCED (1/1.7), PERFORMANCE (1/2), ULTRA PERF. (1/3). The RENDER SCALE choice follows the game's row of that name; with any other choice the row has no effect |
| SHARPNESS | Sharpening applied after upscaling; OFF to 100%, default 40% |

The interface is drawn at window resolution over the upscaled picture.

## Limits

- Motion vectors cover camera movement. Characters and other moving objects can ghost or shimmer.
- The first-person weapon is treated as moving with the camera; its own animation has no motion vectors.
- FSR 2 speckles the weapon, whose animation it takes for standing still. FSR 3 and 4 show far less of it.
- FSR works on its own samples over several frames, so MSAA adds cost with little gain while it is on.

## What was checked

One mission (level 03) at 1280x720 on a Radeon RX 7600 XT under Proton Experimental, driven in a headless session: FSR 4.1.1, 3.1.6 and 2.3.4 at QUALITY, and FSR 4 at NATIVE AA and ULTRA PERF., standing, strafing and turning, and through the pause menu with the version and quality switched there. Their frame cost was not measured, and no other level, window size or Windows system was tried.

## FSR libraries

The package carries AMD's signed `amd_fidelityfx_loader_dx12.dll` and `amd_fidelityfx_upscaler_dx12.dll` from [FSR SDK 2.4.0](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), fetched and checked by hash at build time. Their licence is in `assets/fidelityfx/AMD-FidelityFX-license.md`. This mod is GPLv3 with the additional permission in [EXCEPTION.md](EXCEPTION.md) to convey it together with those libraries.
