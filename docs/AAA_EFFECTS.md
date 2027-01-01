# Hi-Z, exposure and contact shadows

These shaders are application-owned rendering passes. Compile them with
`cmake --build build --target isabell_shaders`. The
`isabell_aaa_effects.h` header provides matching push-constant layouts,
mip planning and a CPU exposure reference. The helpers do not allocate GPU
resources or record passes.

## Hi-Z occlusion

Use `isabellPlanHiZ` for Vulkan mip dimensions, including the base level.
Create an R32_SFLOAT storage and sampled image. Dispatch `hiz_reduce.comp`
with 8x8 workgroups for each mip. Bind the source depth view at binding 0 and
the destination single-mip storage view at binding 1. For mip 0 the source
is the full-resolution opaque depth image. Subsequent dispatches read the
previous mip through a single-level view. Push a uint reversed-depth flag.
Insert compute write-to-read barriers between levels and transition the
finished pyramid for sampling.

`hiz_cull.comp` reads std430 bounds (two vec4s per AABB) at binding 0,
writes uint visibility flags at binding 1, samples the full pyramid at
binding 2 and reads a std140 view-projection matrix at binding 3. Push
`IsabellHiZCullParams` and dispatch ceil(count/64) groups. A zero flag
means occluded. Synchronize flags before consuming them. Supply the actual
level count and a nonnegative depth bias. The matrix and image coordinates
must match the depth pass. Near/far plane crossings remain visible.

Use current-frame opaque depth or conservatively handle camera motion and
moving occluders when reusing previous-frame depth. Background must contain
the far clear value (1 for standard depth, 0 for reversed depth). MSAA depth
must be conservatively resolved before this pass.

## Auto exposure

Clear 256 uint histogram bins at binding 1, then dispatch
`exposure_histogram.comp` in 16x16 groups with linear HDR at binding 0.
Both compute passes use `IsabellExposureParams`. Use finite log limits,
positive key and exposure bounds, nonnegative rates and frame time.
Synchronize histogram writes before dispatching one workgroup of
`exposure_adapt.comp`. Binding 2 is a persistent float exposure buffer,
initialized to 1. Synchronize its writes before reading it in
`exposure_tonemap.frag` at binding 1. That pass reads HDR at binding 0
and outputs linear color for an sRGB target. Retain exposure across frames
and synchronize reuse with in-flight frames. Black pixels are excluded.

## Contact shadows

`contact_shadows.frag` traces toward a view-space light direction using
view-space positions at binding 0 and a std140 projection matrix at binding
1. Position alpha is zero for background and positive for geometry. Push
`IsabellContactShadowParams`; length, thickness and bias use view-space
units. Steps are clamped to 1–64. The output is visibility. Multiply it into
the corresponding direct light contribution. Screen-space traces miss
off-screen and hidden geometry, so retain the existing shadow maps.
