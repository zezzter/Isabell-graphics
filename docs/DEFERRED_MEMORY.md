# Compact deferred rendering

The windowed deferred example packs its G-buffer to reduce attachment
footprint. Use the matching `gbuffer.frag` and `deferred.frag` together.

- Albedo requests RGB8 UNORM (24 logical bits) if color attachment and
  sampling are supported. Otherwise it uses RGBA8.
- Normals use octahedral encoding in RG8 UNORM, with RGBA8 fallback.
  Use nearest sampling for the packed normal.
- World position remains RGBA16 float. Alpha is zero for background and
  stores `0.5 + 0.5 * roughness` for geometry.
- Depth uses D16 UNORM when supported and D32 float otherwise.

RGB8 support is device dependent. Vulkan may pad or align allocations,
so logical bits do not guarantee physical allocation size. D16 can reduce
depth precision, especially with a large far/near ratio.

The default internal scale is 0.75. Set `ISABELL_GBUFFER_SCALE` to a
value from 0.1 to 1.0. The default logical G-buffer budget is 32 MiB across
swapchain images. Set `ISABELL_GBUFFER_BUDGET_MIB` to change it. The
planner reserves 20% headroom and reduces scale when needed, rounding
extents down to multiples of eight where possible. The estimate excludes
swapchain images, driver overhead and other resources. It is evaluated
when the demo creates its frame resources.

```sh
ISABELL_GBUFFER_SCALE=0.65 ISABELL_GBUFFER_BUDGET_MIB=16 \
  ./build/isabell_window_deferred pbr.vert.spv gbuffer.frag.spv post.vert.spv deferred.frag.spv
```

On Radeon Vega 8, the 900x600 window selected RGBA8, RG8, RGBA16F and D16
with a 672x448 G-buffer. The logical attachment estimate was 16 bytes per
pixel, versus 28 previously. Three runs measured 59.03, 58.38 and 59.94 FPS.
Device-wide VRAM peaks were 770.2, 773.6 and 773.1 MiB. Background usage
varied, so these readings cannot isolate the demo's allocation. Lower
internal resolution and quantized normals can reduce image quality.
