# Isabell 1.x

**Experimental Vulkan-based graphics API and rendering helpers in C11.**

Isabell provides explicit GPU resource and command handling alongside 2D, 2.5D
and 3D rendering examples. The project is under active development. APIs and
feature behavior may change, and production readiness has not been established.

## Quick start

Requirements are CMake 3.16+, a C11 compiler, and a Vulkan loader and compatible
GPU driver. SDL2 is optional for window examples. Install `glslc` or
`glslangValidator` to compile the example shaders.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/isabell_example
```

With SDL2 and a shader compiler available, run a window example.

```sh
cmake --build build --target isabell_shaders isabell_window_deferred
./build/isabell_window_deferred build/shaders/pbr.vert.spv build/shaders/gbuffer.frag.spv build/shaders/post.vert.spv build/shaders/deferred.frag.spv
```

On multi-configuration generators, executables may be under `build/Release/`.
Shader compilation is available only when CMake finds a supported compiler.

## Features

The 1.x development series includes these building blocks.

| # | Feature | Implementation |
|---|---|---|
| 1 | PBR and image-based lighting | [PBR](include/isabell/isabell_pbr.h), [IBL](include/isabell/isabell_ibl.h) |
| 2 | Cascaded directional shadows | [Cascades](include/isabell/isabell_cascades.h) |
| 3 | GPU skinning | [Skinning](include/isabell/isabell_skinning.h) |
| 4 | Compute pipelines | [Compute](include/isabell/isabell_compute.h) |
| 5 | GPU-driven draws and frustum culling | [Culling](include/isabell/isabell_culling.h) |
| 6 | Texture mip streaming | [Streaming](include/isabell/isabell_streaming.h) |
| 7 | MSAA | [MSAA](include/isabell/isabell_msaa.h) |
| 8 | HDR targets and tone mapping | [Post example](examples/window_post.c) |
| 9 | Deferred rendering | [Deferred example](examples/window_deferred.c) |
| 10 | Screen-space ambient occlusion | [Deferred shader](examples/shaders/deferred.frag) |
| 11 | Screen-space reflections | [Deferred shader](examples/shaders/deferred.frag) |
| 12 | Async compute queue | [Advanced device](include/isabell/isabell_advanced.h) |
| 13 | Bindless texture table | [Advanced device](include/isabell/isabell_advanced.h) |
| 14 | GPU buffer arenas | [Buffer pool](include/isabell/isabell_pool.h) |
| 15 | SPIR-V descriptor reflection | [Reflection](include/isabell/isabell_reflection.h) |
| 16 | Render graph image and buffer barriers | [Image graph](include/isabell/isabell_image_graph.h), [buffer graph](include/isabell/isabell_buffer_graph.h) |
| 17 | GPU particles | [Particles](include/isabell/isabell_particles.h) |
| 18 | Occlusion queries | [Occlusion](include/isabell/isabell_occlusion.h) |
| 19 | Motion vectors | [Motion](include/isabell/isabell_motion.h) |
| 20 | Pipeline cache import and export | [Compute and cache](include/isabell/isabell_compute.h) |

The [feature guide](docs/FEATURE_GUIDE.md#textured-pbr-and-temporal-effects) also
covers textured PBR, bloom, temporal resolve and motion blur.

The repository also includes SDL2 presentation, 2D quad batching, sprite atlas
helpers, camera math, GPU timestamps, renderer utilities and offscreen readback.

## Documentation

- [Feature guide](docs/FEATURE_GUIDE.md) — usage, examples, synchronization and limitations
- [Upstream and provenance](docs/UPSTREAM.md) — Vulkan-Headers attribution and compatibility
- [Contributing](CONTRIBUTING.md) — build and test workflow
- [Public headers](include/isabell/) — C API reference
- [Examples](examples/) — window and offscreen programs

## Build options

| CMake option | Default | Purpose |
|---|---|---|
| `ISABELL_BUILD_EXAMPLE` | ON | Build examples and benchmarks |
| `ISABELL_WINDOW_SDL2` | ON | Enable SDL2 backend when available |
| `ISABELL_COMPILE_EXAMPLE_SHADERS` | ON | Generate shader targets when a compiler is found |
| `BUILD_TESTING` | ON | Build tests |

## Repository layout

```text
include/isabell/  Public C headers
src/              Runtime and rendering implementations
examples/         Demo programs and GLSL shaders
tests/            CPU tests and manual GPU tests
benchmarks/       CPU and GPU benchmarks
docs/             Feature guide and upstream notes
```

## License and compatibility

Licensed under [Apache License 2.0](LICENSE). The core header derives from
Khronos Vulkan-Headers. Loader exports and extension strings retain their Vulkan
names. See [upstream notes](docs/UPSTREAM.md) for attribution and compatibility.


For the additional material, post-processing, world rendering, glTF and
virtual texture building blocks, see [Rendering extensions](docs/RENDERING_EXTENSIONS.md).
