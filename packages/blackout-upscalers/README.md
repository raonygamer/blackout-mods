# Upscalers

AMD FSR upscaling, anti-aliasing and frame generation for BLACK. Settings are under **Options > DISPLAY > MONITOR**. Needs Runtime 2.33.0 and a host of the same date.

UPSCALER chooses the upscaler. While that row is focused, X on a controller or F on a keyboard opens its settings, QUALITY and SHARPNESS.

| Setting | Meaning |
| --- | --- |
| UPSCALER | OFF (default), AUTO (the version AMD's library picks for the graphics card), or one of FSR 4, FSR 3 and FSR 2. Versions the library does not offer on this card are skipped |
| QUALITY | How large the world is drawn before it is upscaled: NATIVE AA (full size, anti-aliasing only), QUALITY (default, 1/1.5 of the window per axis), BALANCED (1/1.7), PERFORMANCE (1/2), ULTRA PERF. (1/3). The RENDER SCALE choice follows the game's row of that name; with any other choice the row has no effect |
| SHARPNESS | Sharpening applied after upscaling; OFF to 100%, default 40% |

| FRAME GEN. | OFF (default) or ON. Needs an upscaler: with UPSCALER OFF the row has no effect |

The interface is drawn at window resolution over the upscaled picture.

## Frame generation

FRAME GEN. adds a generated frame before each of the game's, with FSR 3's frame generation over whichever upscaler is chosen. While it is on, AMD's swap chain takes the place of the game's and paces the presents. Switching it, or UPSCALER to OFF, replaces the swap chain at once.

- The display receives up to twice the frames the game renders. With VSYNC on, the display's refresh rate limits the two together: on a 120 Hz screen the game then renders at most 60 frames a second.
- Each rendered frame is held back so that the generated one before it can be shown, which adds delay between input and picture. No latency reduction is applied.
- Menus over a still picture and videos are presented as they are.
- The interface is kept out of the interpolation by comparing the picture with and without it. While a post-processing effect filters the whole frame, interface included, that comparison is not made, and moving the camera can smear the HUD in generated frames.
- The FPS counter counts rendered frames.

## Limits

- Motion vectors cover the camera and, from a host of 2026-12-04 on, the movement of characters, objects and the weapon. Geometry seen for the first time can ghost for a frame.
- FSR works on its own samples over several frames, so MSAA adds cost with little gain while it is on.

## What was checked

One mission (level 03) at 1280x720 on a Radeon RX 7600 XT under Proton Experimental, driven in a headless session: FSR 4.1.1, 3.1.6 and 2.3.4 at QUALITY, and FSR 4 at NATIVE AA and ULTRA PERF., standing, strafing and turning, and through the pause menu with the version and quality switched there. Their frame cost was not measured, and no other level, window size or Windows system was tried.

Frame generation (mod 0.3.0) was checked the same way with FSR 4: AMD's debug markers showed rendered and generated frames alternating; generated frames alone were looked at while turning and walking; FRAME GEN. and UPSCALER were switched in the pause menu, the window was resized to 1024x576 and the game was closed with it on. It also ran on a CPU Vulkan device. Not tried: HDR10 output, Windows, other graphics cards, input delay and frame pacing on a real display.

## FSR libraries

The package carries AMD's signed `amd_fidelityfx_loader_dx12.dll`, `amd_fidelityfx_upscaler_dx12.dll` and `amd_fidelityfx_framegeneration_dx12.dll` from [FSR SDK 2.4.0](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), fetched and checked by hash at build time. Their licence is in `assets/fidelityfx/AMD-FidelityFX-license.md`. This mod is GPLv3 with the additional permission in [EXCEPTION.md](EXCEPTION.md) to convey it together with those libraries.
