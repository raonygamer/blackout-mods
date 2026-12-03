# Ray Tracing

Hardware ray tracing for BLACK. Settings are under **Options > DISPLAY > GRAPHICS > RAY TRACING**. It needs a graphics card and driver with DirectX Raytracing 1.1 and shader model 6.5; on anything else the rows read UNSUPPORTED and the game draws as before.

## What it does so far

The mod follows the level units the game streams, builds a ray tracing scene from their static geometry and can show it over the game:

| Debug view | Shows |
| --- | --- |
| GEOMETRY | The traced scene alone, shaded by surface direction and tinted by streaming slot |
| ALIGNMENT | The traced scene compared with the game's depth: green they agree, blue missing from the traced scene, yellow the game draws something nearer (characters, props), red the traced scene is nearer |

Blended and cut out surfaces, instanced scenery, moving objects and characters are not in the traced scene. No lighting effect is applied yet.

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
