# Frame efficiency

## Image allocations

The transient graph batches compatible color images into an
`IsabellImageArena`. It respects each image's memory requirements and checks
the allocation limit before allocating. If images have no common device-local
memory type, the graph falls back to individual allocations. An arena owns the
memory for all its images. Destroy it with `isabellDestroyImageArena` after
GPU use completes. The arena reduces allocation count, and alignment can add
padding.

## Streaming and virtual textures

Use `isabellPlanStreamMip` to choose a mip fitting a per-frame RGBA8 upload
budget. This is a CPU policy. Ordinary stream textures allocate the full image
up front. To enqueue a mip, use `isabellQueueImageMipUpload` with the correct
extent and old layout. Retry NOT_READY later, flush before exposing the new
view, and keep resources alive until completion. Synchronize previous uses
before overwriting a mip.

Build a caller-owned power-of-two table at least twice the slot count with
`isabellBuildVirtualPageIndex`. Query with `isabellFindVirtualPage` and
rebuild after changing slot contents. Existing linear cache operations remain
available.

## Lighting and effects

The clustered builder filters lights by depth slice before testing individual
clusters. Use `isabellBuildLightClustersWithScratch` with one uint32 per light
to avoid per-call scratch allocation. Buffer pool metadata is recycled.

For SSGI, render `ssgi.frag` at half resolution, then use
`ssgi_resolve.frag` with low-resolution GI and full-resolution view-space
position and normal maps. Its push constants are depth scale, normal power
and two padding floats. Reproject the resolved GI using the existing temporal
resolve and motion vectors if history is available. Invalidate history on
camera cuts. This is an application-owned pass sequence.

Fog selects 8 to 32 steps based on ray length and density. TAA and temporal
upscaling use a five-sample cross neighborhood. These changes can alter
quality and require scene-specific visual checks.

## Scheduling

`isabellTryPresentRecorded` polls fences and image acquisition. On NOT_READY,
do other work or wait for events before retrying. On OUT_OF_DATE, call the
blocking presentation path to recreate the swapchain. The platform's present
call can still block. Direct frame schedulers already accept timeout zero in
`isabellBeginFrame`.

The CPU tests and Vulkan arena, upload, skinning and visibility tests cover
basic behavior. Measure GPU timestamps and memory on the target device before
claiming speedups. The deferred example's measured results are in
[deferred memory](DEFERRED_MEMORY.md).
