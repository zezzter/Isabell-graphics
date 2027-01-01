# Screen effects

Build the `isabell_shaders` target to compile the example shaders when a GLSL
compiler is available. Use a fullscreen triangle pipeline with a sampled
final color layout for intermediate passes. The application owns the passes,
images, synchronization and descriptor lifetimes.

## Bloom

Call `isabellPlanBloom` with the scene extent and a caller-owned array. It
returns half-size levels, rounding up odd dimensions and stopping at 1x1 or
capacity. Skip bloom for a 1x1 input. Allocate a target per level and separate
targets for upsample results. Run `bloom_down.frag` with
`IsabellBloomDownParams` and `isabellCreateBloomDownDescriptors`, enabling
bright extraction on the first pass only. Run `bloom_up.frag` with the low
and high images using `isabellCreateBloomPairDescriptors` and
`IsabellBloomUpParams`. Composite scene and bloom with the same pair helper
and `IsabellBloomCompositeParams`. The composite shader includes tone mapping
and outputs linear color for an sRGB target.

## Screen-space GI

`isabellCreateSsgiDescriptors` binds view-space position, view-space normal,
albedo and direct HDR lighting in that order. Position alpha must be zero for
background. Push `IsabellSsgiParams` to `ssgi.frag`. The output is indirect
diffuse only; add it to the direct lighting in a later pass. Offscreen
geometry cannot contribute.

## Volumetric fog

`isabellCreateFogDescriptors` binds scene, world position, 3D density and
light depth, followed by a uniform buffer containing `IsabellFogUniforms`.
Use a valid aligned uniform offset and matching depth convention. The shader
uses 32 fixed steps. Position alpha zero bypasses fog. Supply a nonzero light
direction and valid transforms.

## Atmospheric sky

`atmosphere.frag` needs `IsabellSkyParams` as fragment push constants and no
descriptors. Supply an inverse view-projection matrix, camera position and
a nonzero sun direction with intensity in W. This is an analytic sky
approximation. The 96-byte push range must be included in the pipeline layout.

## Temporal upscaling

Use `isabellCreateTemporalDescriptors` for current low-resolution HDR,
previous output-resolution history and UV velocity. Use
`IsabellTemporalParams` with `temporal_upscale.frag`. Allocate the two history
targets at output resolution, bind a valid previous view on the first frame
and set valid to zero. Invalidate on camera cuts or extent changes. The
current implementation uses neighborhood clamping and bilinear sampling.
Synchronize history reuse across in-flight frames.

Use `isabellCmdScreenEffectParams` for fragment push constants with the exact
structure size and matching pipeline layout. Destroy descriptor resources
only after GPU use completes. CPU tests cover bloom planning and invalid
inputs. Visual quality and GPU execution require device testing.
