# Isabell 1.x

**A Vulkan-based graphics API in development.**

**Version series:** Isabell 1.x (planned)

Isabell is an upcoming graphics API designed to provide a clear, modern foundation for rendering. Built on Vulkan, the project aims to bring explicit GPU control together with a more approachable interface for graphics developers.

> **Project status:** Experimental implementation. The rendering helpers and demos are available for development and evaluation. Production readiness and API stability are not yet guaranteed.

## Repository layout

```text
include/isabell/  Public C headers
src/              Runtime and GPU operations
examples/         Runnable examples
benchmarks/       Performance comparisons
docs/             Upstream and compatibility notes
```

## Project goals

- **Vulkan foundation** — Build on Vulkan's explicit graphics and compute model.
- **Clear API design** — Keep resource ownership, command recording, and synchronization understandable.
- **Rendering performance** — Aim for low overhead and predictable GPU workloads.
- **Developer experience** — Provide documentation and practical examples as the API develops.

## Feature status

The 1.x development series currently includes the following building blocks.
Each entry links to its public header where applicable.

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

The repository also includes an SDL2 window backend, 2D quad batching, sprite
atlas helpers, camera math, GPU timestamps and offscreen readback. These are
experimental components. Hardware support varies, and full game-engine systems
such as asset import, a scene database and automatic frame scheduling remain
application responsibilities.

## C core header

The [isabell.h](include/isabell/isabell.h) header provides Isabell-prefixed C types, constants, and command aliases derived from Khronos Vulkan-Headers. Loader exports and extension strings retain their Vulkan names for compatibility. See [UPSTREAM.md](docs/UPSTREAM.md) for attribution, scope, and compatibility notes.

```c
#include <isabell/isabell.h>

IsabellApplicationInfo app = {
    .sType = ISABELL_STRUCTURE_TYPE_APPLICATION_INFO,
};
```

The header requires a compatible Vulkan loader and driver to execute graphics commands. Platform surface headers and C++ bindings are outside the initial core.

## Shader and buffer resources

The public header `<isabell/isabell_resources.h>` provides device-local buffers with optional synchronous staging upload. Use vertex, index, or uniform buffer usage flags as needed. Destroy buffers only after GPU work using them has completed.

`isabellLoadShaderSpirv` creates a shader module from aligned SPIR-V words. Release it with `isabellReleaseShader` when it is no longer needed. Graphics pipelines and optional shader compilation are available.

## Graphics pipeline

`<isabell/isabell_pipeline.h>` provides a triangle-list pipeline with up to three color attachments, render pass, framebuffer helpers, and draw recording commands. Supply vertex and fragment modules, the color format, and the desired final image layout. Viewport and scissor are dynamic. Optional vertex descriptions, descriptor layouts, and push constants can be supplied in the pipeline description.

The example GLSL sources live in `examples/shaders/`. If `glslc` or `glslangValidator` is installed, build the `isabell_shaders` target to generate SPIR-V under the build directory. The optional SDL2 backend exposes borrowed swapchain views, format, extent and device through `isabellGetWindowImages` when color attachments are supported. Register `isabellSetWindowImagesRelease` to release dependent framebuffers before views are destroyed. Use `isabellPresentRecorded` to record rendering for the acquired image.

## Getting started

The initial runtime creates a Vulkan instance, lists available GPU adapters, creates a logical device with one graphics queue, and submits an empty command buffer. Build with CMake, a C11 compiler, and a Vulkan loader and driver installed.

```sh
cmake -S . -B build
cmake --build build
./build/isabell_example
```

On multi-configuration generators, the executable may be under `build/Debug/`. The example lists adapters, initializes a graphics device on the first adapter, and submits an empty command buffer. Destroy command pools before their device. The submit helper waits for the graphics queue to become idle. Destroy graphics devices before destroying their context. The clear demo writes a solid-color offscreen image to a PPM file. Triangle and cube window examples are also available.

To test offscreen clear and readback, run:

```sh
./build/isabell_clear_example
```

This writes `isabell-clear.ppm` in the current directory. The blocking `isabellClearPixels` helper in `include/isabell/isabell_clear.h` returns RGBA8 pixels to caller-owned memory.

### Window presentation

If SDL2 development files are available, CMake builds the optional SDL2 window backend and demo. Run:

```sh
./build/isabell_window_example
```

Pass a frame count, such as `60`, to exit automatically. Set `ISABELL_WINDOW_SDL2=OFF` to disable the backend. The window API is declared in `<isabell/isabell_window.h>` and is available when the `ISABELL_HAS_SDL2` target definition is set.

The demo presents a clear color using a swapchain. It keeps two frames in flight, reuses command pools and synchronization objects, and recreates the swapchain after resize. Window calls run on the main thread. The backend currently requires a graphics queue that also supports presentation and swapchain images supporting transfer destination usage. GPU resources are released when the window is destroyed.

### Reusing clear resources

For repeated clears with the same dimensions and color, create an `IsabellClearSession` with `isabellCreateClearSession`, call `isabellReadClearSession` as needed, then destroy the session before its device. The session reuses the image, staging buffer, mapping, and recorded commands. Calls are blocking and must be serialized.

Run the local comparison with:

```sh
./build/isabell_clear_benchmark
```

The benchmark compares one-shot and reused Isabell clears, checks pixel equality, and reports setup separately. Results depend on the GPU and driver. It does not compare Isabell against native Vulkan.

Use `Isabell::Isabell` as the CMake target and include `<isabell/isabell_runtime.h>` to access the context API.

The lower-level `isabell.h` header is also available for direct access to the derived C API.

## Contributing

Ideas and design feedback are welcome through GitHub Issues. Contribution guidelines will be added as the project takes shape.

## License

Isabell is licensed under the [Apache License 2.0](LICENSE). You may use, modify, and distribute it, including for commercial purposes, subject to the license terms.

- **Attribution** — Redistributed copies must include the license and retain applicable copyright and attribution notices. Modified files must be marked as changed.
- **Patents** — Contributors grant a patent license for claims covered by the Apache 2.0 terms.
- **Project name** — The license does not grant rights to use the Isabell name or trademarks beyond the limited uses allowed by the license.

## Depth, textures and descriptors

Set `depthFormat` to a supported D32 or D16 format in the pipeline description to enable depth testing and writes. Create a depth image with `isabellCreateDepthImage` and use `isabellCreateDepthFramebuffer`. Use a separate depth image per concurrently used framebuffer, or synchronize access.

`<isabell/isabell_images.h>` provides synchronous RGBA8 texture upload and single-level samplers. `<isabell/isabell_descriptors.h>` creates a single descriptor set, writes texture or buffer bindings, and records graphics descriptor binding. Release resources after GPU work completes.

With SDL2 and a GLSL compiler, build the triangle example and shaders:

```sh
cmake -S . -B build
cmake --build build --target isabell_window_triangle isabell_shaders
./build/isabell_window_triangle build/shaders/triangle.vert.spv build/shaders/triangle.frag.spv
```

The window example uses a color-only pipeline. Depth and texture support are available through the resource API.

## 3D scene and lighting

The scene helpers in `<isabell/isabell_scene.h>` bind vertex/index buffers and
provide column-major matrices for a right-handed camera, perspective and
rotation. Perspective uses a [0, 1] depth range and flips Y for Vulkan.
The scene constants helper expects a vertex-stage push constant range of
128 bytes containing MVP followed by the model matrix.

The SDL2 cube demo uses indexed geometry, a depth attachment per swapchain
image and simple diffuse lighting with an ambient term. Its normal transform
assumes rigid transforms or uniform scale.

```sh
cmake -S . -B build
cmake --build build --target isabell_window_cube isabell_shaders
./build/isabell_window_cube build/shaders/cube.vert.spv build/shaders/cube.frag.spv
```

Pass an optional frame count after the shader paths to exit automatically.
Shader compilation requires glslc or glslangValidator.

## Mipmaps and buffer pooling

`isabellCreateMipTextureRGBA8` uploads RGBA8 pixels and generates the full mip
chain with GPU blits when the format supports linear blitting. It returns the
level count for `isabellCreateMipSampler`. Uploads currently wait for the
graphics queue. The original texture helper still creates one level.

`<isabell/isabell_pool.h>` provides a persistently mapped, host-coherent
buffer arena. Allocate aligned slices, write through their mapped pointers and
bind the shared buffer with each slice's offset. Free slices are coalesced.
The pool is intended for reusable CPU-written data. Memory placement is chosen
for host visibility and may differ from device-local VRAM.

The caller must synchronize GPU use before overwriting or releasing slices and
before destroying the pool. Pool operations require external synchronization.
Use the physical device's alignment limits for uniform and storage buffers.

Performance, memory usage and runtime validation remain to be measured in
the next testing stage.

## Live demo telemetry

The cube window title and console update once per second with presented-frame
FPS, the Vulkan device name, and available Linux DRM GPU busy and VRAM counters.
VRAM is device-wide usage, including other applications. GPU busy and VRAM show
N/A when the driver does not expose the corresponding sysfs counters or the
device cannot be uniquely matched. These counters do not establish leak freedom.

## Batched quads for 2D and 2.5D

`<isabell/isabell_batch.h>` collects quads in a persistently mapped vertex
buffer and uses a pre-uploaded index buffer. One batch records one indexed draw.
Vertices carry clip-space XYZ, UV and color. The sample shader uses one texture
atlas descriptor. Use a depth-enabled pipeline for 2.5D depth testing.

Create one batch per in-flight resource slot. Call `isabellBeginQuadBatch`
only after its previous GPU work has completed. The window record callback
waits for earlier rendering of the acquired image, allowing a batch per image.
The current sample pipeline writes opaque colors. Transparent sprite blending
and sorting require additional pipeline and ordering support.

```sh
cmake --build build --target isabell_window_batch isabell_shaders
./build/isabell_window_batch build/shaders/batch.vert.spv build/shaders/batch.frag.spv
```

The demo submits 1,000 quads in one draw. Batches up to 16,384 quads use
16-bit indices, halving index storage and upload size. Larger batches use
32-bit indices. The demo accepts optional frame and quad counts after the
shader paths. Comparative GPU and CPU timing
measurements are still needed to quantify the speedup.

## Transparency

Set `IsabellGraphicsPipelineDesc.blendMode` to `ISABELL_BLEND_ALPHA`,
`ISABELL_BLEND_PREMULTIPLIED` or `ISABELL_BLEND_ADDITIVE`. The default
`ISABELL_BLEND_OPAQUE` preserves existing behavior. Premultiplied mode expects
RGB already multiplied by alpha. For transparent 3D or 2.5D objects, set
`disableDepthWrite` and draw back-to-front with depth testing enabled as needed.
The renderer does not sort transparent geometry automatically. The batch
window example demonstrates straight-alpha blending with overlapping quads.

## Render features

The public header `<isabell/isabell_render.h>` adds sampled render targets,
shadow targets, a 2D camera matrix, orthographic projection, clipped scissors,
indexed instancing and material binding. Material binding expects a compatible
descriptor set and a fragment-stage vec4 push constant at the supplied offset.
Use `isabellCmdClipRect` inside a pass and skip drawing if it returns zero.
The pipeline's initial viewport and scissor cover the full framebuffer.

Render targets use a pipeline with final layout
`ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL`. The render pass includes
fragment-read dependencies. Use separate targets for frames that can overlap.
The shadow example stores light-space depth in an R32 float color target with
a depth attachment and samples it with a 3x3 filter. It uses a fixed bias and
local-space normals for the cube lighting.

`<isabell/isabell_graph.h>` orders up to 64 callbacks using explicit dependency
bits and rejects cycles. Passes remain responsible for GPU resource transitions.
GPU timers require a timestamp-capable graphics queue and a separate timer per
in-flight use. Read results after completion or handle NOT_READY.

The SDL2 examples exercise offscreen rendering, tone mapping with a small
bright-neighbor filter, shadow mapping and GPU timestamps. Shader compilation
requires glslc or glslangValidator.

```sh
cmake --build build --target isabell_window_post isabell_window_shadow isabell_shaders
./build/isabell_window_post build/shaders/triangle.vert.spv build/shaders/triangle.frag.spv build/shaders/post.vert.spv build/shaders/post.frag.spv
./build/isabell_window_shadow build/shaders/shadow.vert.spv build/shaders/shadow.frag.spv build/shaders/shadow_lit.vert.spv build/shaders/shadow_lit.frag.spv
ctest --test-dir build --output-on-failure
```

## Image graph, visibility and sprites

The optional `<isabell/isabell_image_graph.h>` extends the render graph with
declared image entry and exit states. It inserts image barriers before passes.
Callbacks must perform any transitions from their declared entry to exit state.
The graph handles a single graphics queue and fragment-stage sampling. Supply
the actual initial state on each recording, or UNDEFINED when discarding
contents after previous GPU use has completed. Images must not alias.
The post-processing example demonstrates the image graph.

`<isabell/isabell_visibility.h>` extracts Vulkan clip-space frustum planes,
tests spheres and AABBs, selects distance-based LODs with hysteresis, and
records one indexed indirect draw. The cube example accepts `indirect` after
the frame count to exercise the indirect path. Indirect buffers must contain
a valid command and have INDIRECT_BUFFER usage.

`<isabell/isabell_sprite.h>` provides regular atlas UVs, time-based animation
frame selection and a rectangle helper for quad batches. Atlas frames assume a
regular grid without padding or spacing. Sprite positions are clip coordinates.

The CPU helper tests and the post-processing and indirect cube demos cover
these paths. Buffer transitions are available through the separate buffer graph below.
Compute sampling, queue-family ownership and aliased images remain outside the image graph helper's scope.

## GPU buffer arenas, compute and pipeline caches

`<isabell/isabell_pool.h>` also supports device-local buffer arenas.
Allocate slices with the alignment required by their usage. Device-local
slices have no mapped pointer. Uploads currently use a blocking staging copy;
finish prior GPU use before uploading, freeing or destroying a slice.

`<isabell/isabell_compute.h>` creates compute pipelines on a graphics queue
that supports compute, dispatches work and provides a compute-to-indirect
buffer barrier. Pipeline caches can be shared by graphics and compute
pipelines. Export cache data with a size query followed by a buffer query.
Only reload data previously exported for the same device and driver. A cache
with a mismatched header is rejected.

The compute demo writes an indexed draw command into a device-local slice,
then draws the cube indirectly. It also exercises cache export and reload.

```sh
cmake --build build --target isabell_window_compute isabell_shaders
./build/isabell_window_compute build/shaders/cube.vert.spv build/shaders/cube.frag.spv build/shaders/indirect.comp.spv
```

## GPU culling and PBR

`<isabell/isabell_culling.h>` records sphere-frustum culling, compacts visible
IDs on the GPU and prepares one indexed indirect draw. The sample shader uses
64 threads per workgroup. Bind the three storage buffers described in the
header and initialize the indirect command with the mesh index count and
firstInstance zero. The indirect buffer also needs TRANSFER_DST and INDIRECT
usage. The visible buffer needs room for one uint per object. Both buffers
must be dedicated to the current work or synchronized with other uses.
The helper emits barriers for reuse on the same graphics+compute queue.
Visible ID order is unspecified.

`<isabell/isabell_pbr.h>` provides static linear-color metallic/roughness
materials. The example shaders implement direct GGX lighting and a simple
ambient term. Normal transformation assumes rigid or uniform-scale models.
The IBL example below adds prefiltered environment lighting. Textured material
maps remain future work.

```sh
cmake --build build --target isabell_window_culling isabell_window_pbr isabell_shaders
./build/isabell_window_culling build/shaders/cull.comp.spv build/shaders/culled.vert.spv build/shaders/cube.frag.spv 60
./build/isabell_window_pbr build/shaders/pbr.vert.spv build/shaders/pbr.frag.spv
```

The culling demo reads back the indirect instance count on a finite run and
compares it with the CPU frustum result. The PBR demo shows three material
settings on rotating cubes.

## Cascaded directional shadows

`<isabell/isabell_cascades.h>` builds four light view-projection matrices
from a Vulkan camera view-projection matrix. Supply matching camera near/far
distances, the direction toward the light, shadow resolution, split lambda and
depth padding for off-screen casters. Rebuild when the camera or light changes.
The projections use a rounded bounding sphere and texel snapping.

The example renders one R32 float shadow map with a depth attachment per
cascade. Its fragment shader selects a cascade by camera-space depth, uses
3x3 PCF and blends near split boundaries. Maps are separate per swapchain image.
The example uses a fixed directional light and diffuse shading.

```sh
cmake --build build --target isabell_window_cascades isabell_shaders
./build/isabell_window_cascades build/shaders/shadow.vert.spv build/shaders/shadow.frag.spv build/shaders/cascade_lit.vert.spv build/shaders/cascade_lit.frag.spv
```

## 3D rendering features

The following modules extend the initial 3D renderer. They are building blocks
for an engine and require application-level scene and resource management.

- `isabell_ibl.h` bakes diffuse irradiance and GGX-prefiltered specular mip
  levels from a linear HDR equirectangular image on the CPU. The sample shader
  uses an analytic BRDF approximation. Bake offline or at loading time.
- `isabell_skinning.h` dispatches four-weight GPU skinning. Supply valid joint
  indices for all four slots, normalized weights and column-major skin matrices.
  Its output is ready for vertex input on the same graphics/compute queue.
- `isabell_streaming.h` uploads RGBA8 mips from coarse to fine. Each upload
  waits for the graphics queue and replaces the image view. Rebind descriptors
  after each upload. The full image allocation remains resident in VRAM.
- `isabell_msaa.h` creates multisampled color/depth targets and a resolved
  texture. The post example uses a 4x MSAA HDR target and tone mapping. Check
  format and sample-count support on the target device.
- `isabell_pipeline.h` supports up to three single-sample color attachments.
  The deferred example writes albedo, world normals/roughness and positions
  into a G-buffer, then performs lighting, screen-space ambient occlusion
  and screen-space reflections. The effects use a small fixed sample budget
  and cannot reflect off-screen geometry.
- `isabell_buffer_graph.h` inserts barriers for declared buffer ranges on a
  single queue. Passes own transitions from their entry to exit states.
  Ranges must not overlap. Dependency ordering is explicit.
- `isabell_reflection.h` reflects fixed-size descriptor bindings from SPIR-V
  and merges stages. Runtime arrays, push constants and vertex attributes
  require separate handling.
- `isabell_advanced.h` provides an opt-in Vulkan 1.2 context, a compute queue
  and a partially bound texture table. Create the context with
  `isabellCreateContext12` before requesting bindless support. Check the
  returned result and `separateCompute` for hardware support. The default
  window device does not enable these optional features. Bindless descriptor
  updates require completed GPU use. Async submissions require application
  semaphores and resource ownership transfers or concurrent sharing. The
  compute pipeline helper is `isabellCreateAsyncComputePipeline`.

Build the examples and shaders with a GLSL compiler installed.

```sh
cmake --build build --target isabell_window_ibl isabell_window_deferred isabell_window_post isabell_shaders
./build/isabell_window_ibl build/shaders/pbr.vert.spv build/shaders/pbr_ibl.frag.spv
./build/isabell_window_deferred build/shaders/pbr.vert.spv build/shaders/gbuffer.frag.spv build/shaders/post.vert.spv build/shaders/deferred.frag.spv
./build/isabell_window_post build/shaders/triangle.vert.spv build/shaders/triangle.frag.spv build/shaders/post.vert.spv build/shaders/post.frag.spv
./build/isabell_gpu_features_test build/shaders/skinning.comp.spv
ctest --test-dir build --output-on-failure
```

The manual GPU test verifies skinning by readback, mip uploads and SPIR-V
reflection. It also checks bindless allocation and compute submission when
supported. Performance and memory usage depend on the workload and driver.

## GPU particles, occlusion and motion

The particle example updates 16,384 particles in two alternating storage
buffers and draws additive billboards. The compute step expects a graphics
queue that also supports compute. The sample uses a fixed time step.

```sh
cmake --build build --target isabell_window_particles isabell_shaders
./build/isabell_window_particles build/shaders/particles.comp.spv build/shaders/particles.vert.spv build/shaders/particles.frag.spv
```

Occlusion uses hardware queries around conservative proxy geometry. Draw
opaque occluders first, then issue queries with a compatible pipeline that
disables color and depth writes. Reset the pool outside the render pass and
issue every query before reading. Use one pool per in-flight frame and read
after its submission completes. Change the revision when camera, bounds or
occluders change. Retest hidden objects periodically and keep near-plane or
camera-intersecting bounds visible. Unavailable or stale results remain visible.

The motion pass writes current minus previous UV displacement to an RG16 float
target. Provide current and previous positions and MVP matrices. Rigid meshes
can use the same vertex attribute twice. Supply unjittered matrices for stable
vectors and reset history on camera cuts. The pass does not implement temporal
antialiasing or motion blur.

The manual GPU visibility test renders an occluder, checks hidden and visible
queries, and reads back motion vectors. Compile the shaders first.

```sh
cmake --build build --target isabell_gpu_visibility_test isabell_shaders
./build/isabell_gpu_visibility_test build/shaders/motion.vert.spv build/shaders/motion.frag.spv
ctest --test-dir build --output-on-failure
```

## Small CPU optimizations

For repeated LOD selection, prepare an `IsabellLodTable` with
`isabellPrepareLodTable` and call `isabellSelectPreparedLod` per object.
The threshold array must remain alive and unchanged until the table is replaced.
The original `isabellSelectLod` remains available for one-off calls.

Small occlusion readbacks now use stack storage for up to 128 queries, avoiding
a heap allocation per read. Larger batches use heap storage as before.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target isabell_lod_benchmark
./build/isabell_lod_benchmark
```

The benchmark compares two million CPU LOD selections and checks their
checksums. Results depend on the compiler, CPU and distance distribution.

## Renderer utilities

`<isabell/isabell_util.h>` provides mip level counts, compute dispatch group
counts, aligned render extents for dynamic resolution, centered aspect-fit
rectangles, sRGB/linear conversion and RGBA8 packing.

Render extents round down to the requested alignment where possible and retain
at least one pixel per axis. Fit rectangles can be used for viewport and
scissor setup. Color conversions operate on normalized values. RGBA8 packing
places red in the least significant byte of the integer.

The texture streaming and particle helpers use the mip and dispatch utilities
internally. Run `ctest --test-dir build --output-on-failure` for the CPU tests.
