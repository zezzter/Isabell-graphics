# Rendering extensions

The extensions provide C11 helpers and shader building blocks. They do not
constitute a complete game renderer. The application creates pipelines, binds
resources, schedules passes and synchronizes GPU work. All color lighting and
post-processing inputs should be linear HDR unless stated otherwise.

## Materials and post-processing

- `isabellCreateMappedIblDescriptors` combines an existing mapped material
  uniform, its borrowed base/normal/ORM maps and an environment. Use
  `pbr_maps.vert` and `pbr_maps_ibl.frag`. Set 0 bindings 0–5 are the material
  uniform, base color, normal, ORM, irradiance and prefiltered specular maps.
  Base color uses an sRGB view. ORM and normals use linear views.
- `bloom_down.frag` extracts bright pixels on the first pass when
  `extractBright` is 1. Render successive half-resolution images, then use
  `bloom_up.frag` from smallest to largest, binding the low and corresponding
  high levels. Use `bloom_composite.frag` to combine and tone map. Each pass
  needs a distinct output image and the usual image transitions.
- `temporal_upscale.frag` resolves at output resolution using current color,
  output-resolution history and UV velocity. It uses the same 32-byte push
  layout as `IsabellTemporalParams`. Jitter is in normalized render UV.
  Bind a valid history image even on the first frame and set `valid=0`.
  Invalidate history on camera cuts and resize. The shader is a basic
  reconstruction filter without depth rejection or reactive masks.
- `ssgi.frag` approximates diffuse screen-space bounce from view-space
  position and normal, albedo and direct-light buffers. Position alpha marks
  geometry. Add its result to the lit scene. Off-screen information is absent.

## World rendering

- `isabellBuildTerrainGrid` produces a regular XZ grid from row-major heights.
  `isabellTerrainLod` chooses distance-based levels. Generate lower-resolution
  grids from the same height field and stitch neighboring edges or add skirts
  in the application. `terrain.vert/frag` provide simple slope-based shading.
- `isabellClusterMeshLod` generates an index buffer using spatial vertex
  clustering. It keeps original vertex positions and drops collapsed triangles.
  It can merge UV seams and is intended for offline experimentation.
- `isabellBlendJointPoses` blends local TRS poses using shortest-path
  normalized quaternion interpolation. `isabellBuildJointMatrices` evaluates
  a parent-first hierarchy. Multiply world matrices by inverse bind matrices
  before sending them to the existing skinning pipeline.
- `decal.frag` projects a texture into a unit box using a world-to-decal
  matrix. The position buffer uses alpha 0 for background. Enable alpha blending.
  `isabellProjectDecal` provides the corresponding CPU projection.
- `water.vert/frag` implement a sinusoidal surface, environment reflection and
  screen-space refraction. Supply a separate scene color texture and an
  equirectangular environment. The vertex push block holds the view-projection
  matrix and wave time, amplitude and frequency. Fragment UBO binding 2 holds
  camera position, tint with refraction strength in alpha, and viewport size.
- `atmosphere.frag` renders an analytic sky with a sun disc. It uses an inverse
  view-projection matrix, camera position and sun direction/intensity.
  `height_fog.frag` integrates exponential height density along the view ray
  with approximate directional scattering. It does not implement a 3D fog
  volume or shadowed light shafts. For those, `volumetric_fog.frag` ray marches
  a 3D density texture with a directional light depth map. Its UBO at binding 4
  provides world-to-volume and world-to-light transforms, camera and density,
  light direction and anisotropy, ambient and light color. Use a depth texture
  with conventional increasing [0,1] depth and a matching light projection.

## Assets and virtual textures

- `isabellLoadGltf` loads triangle primitives from glTF/GLB, including local
  positions, normals, UV0, indices, metallic/roughness material factors and
  image references. Missing normals are generated. Images remain encoded and
  external image URIs are relative to the asset. Decode images and upload them
  separately. Separate occlusion and metallic/roughness images may need to be
  packed into ORM. Scene nodes, skin/animation tracks, compressed meshes,
  texture transforms and extensions are not imported. Release with
  `isabellDestroyGltf`.
- `isabellRequestVirtualPage` manages a caller-owned, zero-initialized slot
  array with least-recently-used eviction. Requests in the current frame are
  pinned. The caller must ensure GPU work has finished before reusing slots,
  upload tile data and update page-table entries. `virtual_texture.frag`
  samples an integer page table (RG atlas tile coordinates, B residency flag)
  and falls back to coarser mips. Use a power-of-two virtual tile grid and
  include tile gutters in the atlas. Feedback generation, asynchronous IO and
  GPU synchronization remain application responsibilities.

## Validation

Run `cmake --build build` and `ctest --test-dir build --output-on-failure`.
With glslc or glslangValidator available, build the `isabell_shaders` target.
The CPU tests cover grid generation, clustering, pose blending, projection,
page eviction and a minimal glTF asset. Visual quality and GPU integration
require testing on a Vulkan device.

## Frame scheduling and idle usage

`isabellCreateFrameScheduler` creates up to three command pools and fences,
plus an optional persistently mapped upload buffer partitioned by frame.
Call `isabellBeginFrame`, allocate transient data with
`isabellAllocateFrameUpload`, record commands, then `isabellSubmitFrame`.
The submit call does not wait for the queue. The next begin waits only when
recycling a slot. A zero timeout polls the fence. Align uploads to the device's
limits and do not retain them after their frame slot is reused. The scheduler
is for direct queue submission and is separate from the SDL window's existing
presentation loop. Synchronize access to the queue externally.

For static SDL scenes, call `isabellWaitWindowEvents` while nothing changes
and draw only on a change or animation deadline. The window uses FIFO
presentation. The synchronous `isabellSubmitCommands` remains available for
one-off operations. Texture uploads and some existing helpers still wait for
completion. Measure CPU/GPU frame times and memory on target hardware before
claiming a performance gain.

The manual `isabell_gpu_frames_test` exercises scheduler reuse and upload
bounds on a Vulkan device.

## Transient graph, uploads and clustered lighting

- `isabellCreateTransientGraph` infers image hazards in declaration order,
  schedules passes and reuses identical color images with non-overlapping
  lifetimes. It supports color, sampled and copy-source states. Callbacks must
  leave images in the declared state. Use separate graphs for overlapping
  frames or wait for completion. The allocation limit covers the graph's
  Vulkan image allocations; zero disables the limit. The limit is checked
  after each image is created. Imported images, depth, multi-queue scheduling
  and general heap aliasing are not supported by this helper.
- `isabellGetPoolStats` reports live slices, free space, largest free block
  and allocated Vulkan bytes for a fixed buffer pool. It does not report
  system-wide VRAM budget.
- `isabellCreateUploadQueue` reserves reusable staging slots. Queue buffer
  copies with `isabellQueueBufferUpload`; retry on NOT_READY. The queue uses
  the graphics queue and emits a destination barrier. Keep destinations alive
  until `isabellFlushUploads` completes. Previous destination uses must be
  synchronized. Texture uploads still use the existing synchronous path.
- `isabellBuildLightClusters` creates conservative view-space light lists
  with logarithmic depth slices. The shader `clustered_lighting.frag`
  consumes the ranges, indices and lights as std430 buffers. Use a camera
  looking down -Z and matching projection, UV orientation and depth range.
  The current CPU builder tests each light against each cluster.
- `isabell_clustered_offscreen` renders a procedural G-buffer, clustered
  lighting and readback through the graph. It uploads light data through the
  staging queue and reports GPU graph time when timestamps are supported.
  Build the `isabell_shaders` target and pass `post.vert.spv`,
  `cluster_scene.frag.spv`, `clustered_lighting.frag.spv` and an output PPM
  path to the executable. This example is headless.
