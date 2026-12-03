# Texture Upscaler

Upscales BLACK's textures on your graphics card with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN-ncnn-vulkan), which is linked into the module. Nothing is upscaled until you ask: open **Options → MOD SETTINGS → TEXTURE UPSCALER** and choose **GENERATE**. The game keeps running, and finished textures replace the originals as they are made. Identical copies across levels are upscaled once.

## What is upscaled

Runtime reads every material of the levels, models and weapons on the disc and reports what each texture is used for, before anything is replaced. A texture shared by several materials is treated by its most demanding use.

| Texture | Treatment |
| --- | --- |
| Surface pictures | upscaled, then pulled back towards the original so grain, contrast and colour survive |
| Surface pictures whose alpha gates a reflection | the same, with the alpha restored fully |
| Lightmaps | left as they are |
| Reflection images | left as they are |
| Anything no material describes, including menus, the HUD and particle effects | left as they are |
| Textures the game builds while running, and fonts | left as they are |

The game's materials have no normal maps. By default an upscaled texture keeps the smallest mip the game stores, so one that had a single level still filters the way it did.

## Settings

The mod's page holds what you do:

| Row | Choices | Notes |
| --- | --- | --- |
| STATE | | what is generated, or what is happening |
| GENERATE | button | makes what is missing. Shows a progress bar while it runs |
| STOP | button | keeps what is done. GENERATE continues from there |
| DELETE CACHE | button, press twice | removes every generated texture |
| USE UPSCALED TEXTURES | on, off | off draws the originals and keeps the cache |
| RESTORE DEFAULTS | button | returns every setting to its default and keeps the cache |

Below them are four tabs. Settings hold still while generating.

### NETWORK

| Row | Choices | Default | Notes |
| --- | --- | --- | --- |
| SCALE | 2X, 3X, 4X | 4X | |
| MODEL | GENERAL, ANIME, FAST | GENERAL | FAST is many times quicker and plainer |
| EXTRA PASSES | on, off | off | eight passes per texture for a little more quality |

### FIDELITY

How far a result is pulled back towards its original. Each pass reduces the result to the original's size and adds this share of the difference back, so detail finer than the original stays.

| Row | Choices | Default | Notes |
| --- | --- | --- | --- |
| COLOUR MERGE | 0 to 100% | 75% | 0% keeps what the network made. Higher brings back more grain, contrast and colour, and more of the original's compression blocks |
| COLOUR PASSES | 1 to 5 | 2 | |
| REFLECTION MERGE | 0 to 100% | 100% | alpha that decides where a surface reflects |
| REFLECTION PASSES | 1 to 5 | 3 | |
| OTHER ALPHA MERGE | 0 to 100% | 0% | any other alpha, with the colour's passes |

### CACHE

| Row | Choices | Default | Notes |
| --- | --- | --- | --- |
| FORMAT | BC7, LOSSLESS | BC7 | LOSSLESS is about four times larger |
| BC7 QUALITY | FAST, NORMAL, BEST | NORMAL | BEST compresses much more slowly |
| MIPS | AS ORIGINAL, FULL | AS ORIGINAL | AS ORIGINAL keeps the smallest mip the game stores. FULL goes down to one texel, which changes how distant surfaces and reflections filter |

### PERFORMANCE

| Row | Choices | Default | Notes |
| --- | --- | --- | --- |
| GPU | AUTO, FIRST, SECOND, THIRD | AUTO | |
| GPU USE | BACKGROUND, FULL | BACKGROUND | BACKGROUND uses small tiles and rests between textures |
| BACKGROUND REST | 0 to 400% | 100% | rest after a texture, as a share of the time it took, of at most two seconds of work |
| TILE SIZE | AUTO, 32 to 200 | AUTO | smaller needs less video memory |
| COMPRESSION THREADS | AUTO, 1, 2, 4, 8 | AUTO | AUTO takes a quarter of the processor, up to four threads |

Everything under NETWORK, FIDELITY and CACHE changes the files, so each combination keeps a cache of its own: after a change the game draws the originals until you choose GENERATE, and switching back finds the earlier textures. DELETE CACHE removes them all. PERFORMANCE changes only how they are made.

## Time and space

A full set is about 1400 textures. At 4X with the GENERAL model in the background, expect some tens of minutes and more than 1 GB. The time depends on the graphics card. FAST at 2X is far quicker and smaller. Higher scales also need more video memory while you play.

Textures are cached in `data/mods/blackout-texture-upscaler/cache/<profile>/`, under their disc paths. They are derived from the game's artwork: don't distribute them. Version 1.2.0 starts new caches. Folders made by earlier versions are no longer read, and DELETE CACHE removes them with the rest.

## Requirements

A Vulkan driver, in addition to what the game needs. Without one the module loads and STATE says so. Under Proton and Wine the Windows Vulkan loader they provide is used.

## Build

Fetch the inference sources from the repository root. ncnn names its submodule with an SSH address, which the commands replace:

```sh
git submodule update --init packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan
git -C packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan -c url.https://github.com/.insteadOf=git@github.com: submodule update --init src/ncnn
git -C packages/blackout-texture-upscaler/third_party/Real-ESRGAN-ncnn-vulkan/src/ncnn -c url.https://github.com/.insteadOf=git@github.com: submodule update --init glslang
```

Besides the collection's requirements, building needs `glslangValidator`, and on Linux `llvm-dlltool`. On Windows install the Vulkan SDK. Configuring downloads Vulkan-Headers, [bc7enc](https://github.com/richgel999/bc7enc) and the official Real-ESRGAN models at pinned versions.

Build the `blackout-texture-upscaler` target from the collection, or configure this directory independently with the Blackout Runtime SDK 2.23.0 or later.

## Licenses

Module code is licensed under GPL-3.0-only. [License](LICENSE). The package carries the licenses of the models and of what is linked into the module under `assets/licenses/`: Real-ESRGAN (BSD-3-Clause), Real-ESRGAN-ncnn-vulkan (MIT), ncnn (BSD-3-Clause), glslang, Vulkan-Headers and bc7enc.
