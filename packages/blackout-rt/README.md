# Ray Tracing

Hardware ray tracing for BLACK. Settings are under **Options > DISPLAY > GRAPHICS > RAY TRACING**. It needs a graphics card and driver with DirectX Raytracing 1.1 and shader model 6.5; on anything else the rows read UNSUPPORTED and the game draws as before.

## Lightmaps

**Options > DISPLAY > GRAPHICS > LIGHTMAPS** keeps the game's baked lighting and is on by default. Switching it off will replace that lighting with ray traced light, so it needs ray traced global illumination, ambient occlusion and shadows all on. Global illumination and shadows are not made yet: the row reads ON and cannot be changed.

## Ambient occlusion

Rays from every visible surface into the level darken corners, contact lines and enclosed places. The noisy result of one to three rays is cleaned up by the mod's own spatiotemporal variance guided filter (SVGF, [Schied et al. 2017](https://research.nvidia.com/publication/2017-07_spatiotemporal-variance-guided-filtering-real-time-reconstruction-radiance)), which reuses earlier frames and then smooths along surfaces.

Each effect is switched on its own row. While that row is focused, X on a controller or F on a keyboard opens the effect's settings.

| Setting | Meaning |
| --- | --- |
| RAY TRACING | Turns the mod's effects on. Off by default |
| RT QUALITY | LOW: half resolution, 1 ray. MEDIUM (default): half resolution, 2 rays. HIGH: full resolution, 1 ray. ULTRA: full resolution, 3 rays and the widest filter |
| RTAO | Ray traced ambient occlusion; opens the two settings below |
| RTAO STRENGTH | How much of the traced occlusion darkens the picture |
| RTAO RADIUS | How far, in metres, a surface can occlude another |

Occlusion is multiplied into the picture after the world is drawn and before the weapon, effects and interface. It fades out between 60 and 120 metres.

Limits:

- Only the level's static geometry occludes. Characters, moving objects, instanced scenery and cut out surfaces drawn with the world receive occlusion but cast none. What the game draws after the weapon, such as foliage and blended surfaces, gets neither.
- Geometry only a pixel or two wide on screen, such as wires and distant lattices, receives no occlusion: its depth shows no surface direction.
- Occlusion fades with distance but not with the level's fog, so far crevices can look stronger than their surroundings.
- Moving objects have no motion vectors yet, so their occlusion can lag or turn noisy while they move.
- The filter softens the sharpest occlusion, more so at LOW and MEDIUM.

## Debug views

The mod follows the level units the game streams and builds a ray tracing scene from their static geometry.

| Debug view | Shows |
| --- | --- |
| GEOMETRY | The traced scene alone, shaded by surface direction and tinted by streaming slot |
| ALIGNMENT | The traced scene compared with the game's depth: green they agree, blue missing from the traced scene, yellow the game draws something nearer (characters, props), red the traced scene is nearer |
| RTAO | The filtered ambient occlusion alone |

## Building

The shaders need the [DirectX Shader Compiler](https://github.com/microsoft/DirectXShaderCompiler/releases) at build time. Pass `-DBLACKOUT_DXC=/path/to/dxc` when configuring if it is not on `PATH`.

## Testing

`tests` builds a console program that runs the passes on synthetic geometry, without the game:

```sh
cmake -S packages/blackout-rt/tests -B out/build/rt-test -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/packages/blackout-runtime/cmake/toolchains/xwin.cmake" -DBLACKOUT_DXC=/path/to/dxc
cmake --build out/build/rt-test
```

Run `rt_test.exe` on Windows or through Proton. It returns 0 when every check passes and 77 without the required ray tracing support.
