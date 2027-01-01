# Feature guide

Detailed usage and limitations for the rendering helpers. Run the commands from the repository root after building as described in the [README](../README.md).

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

Measure performance and memory usage on the target hardware and workload.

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
The sample uses straight-alpha blending. Sort transparent sprites in the
application when their draw order matters.

```sh
cmake --build build --target isabell_window_batch isabell_shaders
./build/isabell_window_batch build/shaders/batch.vert.spv build/shaders/batch.frag.spv
```

The demo submits 1,000 quads in one draw. Batches up to 16,384 quads use
16-bit indices, halving index storage and upload size. Larger batches use
32-bit indices. The demo accepts optional frame and quad counts after the
shader paths. Measure GPU and CPU timing
on the target workload to quantify performance changes.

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

## Textured PBR and temporal effects

The public implementation is C11. GPU shaders are GLSL compiled to SPIR-V,
as with the existing Vulkan backend.

### Textured PBR

`isabell_pbr_maps.h` creates a material with a base color map, tangent-space
normal map and packed ORM map. ORM channels are occlusion, roughness and
metallic. Use `isabellCreateTextureSrgba8` for sRGB-encoded base color data and
`isabellCreateTextureRGBA8` for linear normal and ORM data. The example shader
derives its tangent frame from position and UV derivatives. The caller owns
the images and sampler. The example uses direct lighting and ambient occlusion;
it does not yet combine the mapped material with IBL.

```sh
cmake --build build --target isabell_shaders isabell_window_pbr_maps
./build/isabell_window_pbr_maps build/shaders/pbr_maps.vert.spv build/shaders/pbr_maps.frag.spv
```

### Bloom

`examples/shaders/bloom.frag` adds a small HDR bright-neighbor filter and
tone mapping. It accepts the same descriptor and push constant layout as
`post.frag` and can be used with the post example:

```sh
./build/isabell_window_post build/shaders/triangle.vert.spv build/shaders/triangle.frag.spv build/shaders/post.vert.spv build/shaders/bloom.frag.spv
```

This single-pass filter produces local halos. Large-radius bloom needs a
downsample/upsample chain.

### Temporal antialiasing and motion blur

`isabell_temporal.h` provides two history targets, Halton jitter, descriptor
creation and resolve parameters for `taa.frag`. Use `post.vert` for the
fullscreen triangle. Read from `targets[readIndex]` and render into
`targets[readIndex ^ 1]`. Supply current HDR color and the UV velocity map from
the motion pass. Bind a valid initialized image for history on the first frame,
set `valid=0`, and advance history after recording the resolve. Invalidate on
camera cuts and recreate targets on resize. Synchronize both targets across
in-flight frames. Jitter values in the push constants are UV offsets in the
same coordinate convention as the velocity map.

`isabell_postfx.h` supplies descriptors and push constants for
`motion_blur.frag`. Run it as a fullscreen pass with the HDR scene and UV
velocity, before tone mapping. The shader caps sample count at 16.

The temporal resolve uses neighborhood color clamping. Depth-based
disocclusion, reactive masks and temporal upscaling remain future work.
Temporal and blur integration require application-managed frame scheduling.
