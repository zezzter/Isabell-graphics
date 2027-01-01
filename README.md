# Isabell

**Experimental Vulkan-based graphics API and rendering helpers in C11.**

Isabell provides explicit GPU resource and command handling for 2D, 2.5D and
3D rendering. Its current building blocks include a frame scheduler, transient
color-image graph, asynchronous staging uploads and clustered lighting.

The project is experimental and under active development. APIs may change,
and production readiness has not been established.

## Quick start

Requirements are CMake 3.16+, C11 and C++ compilers, and a Vulkan loader and compatible
GPU driver. SDL2 is optional for window examples. Install `glslc` or
`glslangValidator` to compile the example shaders, including the clustered
lighting demo.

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

The default build produces `libisabell.so` on Linux. Link with `-lisabell`
and include `<isabell/isabell_runtime.h>`. The library uses the Vulkan loader
at runtime. For a static build, configure with `-DBUILD_SHARED_LIBS=OFF`.

To install the library and headers into a local prefix:

```sh
cmake --install build --prefix ./install
```

On multi-configuration generators, executables may be under `build/Release/`.
Shader compilation uses glslc, glslangValidator or the optional shaderc
wrapper when its shared library is installed. Build `isabell_shaderc` to use
the wrapper directly. See [shader compilation](docs/SHADER_COMPILATION.md).

## Clustered renderer example

The headless example builds a procedural G-buffer, uploads light lists and
renders clustered lighting through the transient image graph. With a shader
compiler available:

```sh
cmake --build build --target isabell_shaders isabell_clustered_offscreen
./build/isabell_clustered_offscreen \
  build/shaders/post.vert.spv \
  build/shaders/cluster_scene.frag.spv \
  build/shaders/clustered_lighting.frag.spv clustered.ppm
```

The example writes a PPM image and reports GPU graph time when timestamps are
available. See [rendering extensions](docs/RENDERING_EXTENSIONS.md) for
resource lifetimes, upload constraints and integration details.

## Hi-Z, auto exposure and contact shadows

The [AAA effects helpers](include/isabell/isabell_aaa_effects.h) add depth
pyramid planning, a CPU exposure reference and shader parameter layouts.
Compute shaders provide Hi-Z visibility and histogram-based exposure.
A fragment shader provides screen-space contact shadows. See
[pass integration](docs/AAA_EFFECTS.md) for bindings, synchronization and limits.

## Screen effects integration

The [screen effects API](include/isabell/isabell_screen_effects.h) provides
bloom pyramid planning and descriptor helpers for bloom, screen-space global
illumination and volumetric fog. It also defines the shader parameter layouts
for atmospheric sky. Temporal upscaling uses the existing temporal descriptors
and parameters with history targets at output resolution. These are building
blocks for application-owned passes. See [screen effects](docs/SCREEN_EFFECTS.md)
for bindings and limitations.

## glTF scenes and animation

The [glTF scene API](include/isabell/isabell_gltf_scene.h) imports node
hierarchies, skin bindings and TRS animation clips from glTF/GLB. It evaluates
STEP, LINEAR and CUBICSPLINE tracks and builds mesh-local joint matrices.
The mesh importer also exposes four joint indices and weights per vertex when
present, imports morph deltas and evaluates animated morph weights. The
bundled meshoptimizer decoder supports EXT_meshopt_compression. Draco
compression is available when the optional Draco development library is found.
See [glTF scene integration](docs/GLTF_SCENES.md) for usage and limits.

## glTF runtime helpers

The [runtime helpers](include/isabell/isabell_gltf_runtime.h) connect scene
animation, morph weights and skinning. A player advances clips and crossfades
poses and morph weights. Helpers resolve node primitive ranges and compute
world-space bounds from base, morphed or skinned vertices. See
[glTF scene integration](docs/GLTF_SCENES.md) for the update order and limits.

## World streaming helpers

The [world streaming API](include/isabell/isabell_world_stream.h) adds terrain
skirts, hysteretic mesh LOD selection, joint keyframe sampling, decal edge
fading and virtual-texture feedback deduplication. These CPU helpers complement
the existing rendering shaders and page cache. See
[world streaming](docs/WORLD_STREAMING.md) for integration details.

## Frame planning

The [frame planning API](include/isabell/isabell_frame_plan.h) provides CPU
helpers for timing averages, dynamic resolution, logical memory budgets,
stable draw sorting and aligned upload ranges. See
[frame planning](docs/FRAME_PLANNING.md) for usage and limitations.

## Shader performance

The deferred and screen-space shaders precompute fixed sampling offsets and
reuse ray transforms. Clustered lighting rejects out-of-range lights using
squared distances. See [shader performance](docs/SHADER_PERFORMANCE.md) for
quality considerations and measurement guidance.

## Memory and frame efficiency

Transient color images can share a device-memory arena. Additional helpers
support nonblocking presentation, budgeted mip uploads, indexed virtual-page
lookup and caller-owned clustered-light scratch storage. The shader set includes
bilateral half-resolution SSGI resolve and adaptive fog sampling.
See [efficiency guide](docs/FRAME_EFFICIENCY.md) for integration and tradeoffs.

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
| `ISABELL_BUILD_SHADERC_WRAPPER` | ON | Build the wrapper when shaderc is available |
| `ISABELL_OPTIMIZE_SHADERC_OUTPUT` | ON | Optimize wrapper-generated shaders |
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

## Compact deferred rendering

The windowed deferred demo reconstructs world positions from sampled depth,
with octahedral normals, RGBA8 albedo/roughness and a budget-aware internal
resolution. Configure
`ISABELL_GBUFFER_SCALE` and `ISABELL_GBUFFER_BUDGET_MIB` to tune memory.
See [deferred memory](docs/DEFERRED_MEMORY.md) for the shader layout and tradeoffs.
