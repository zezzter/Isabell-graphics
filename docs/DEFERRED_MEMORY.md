# Compact deferred rendering

The windowed deferred example uses RGBA8 albedo with roughness in alpha,
octahedral normals in RG8 (RGBA8 fallback), and sampled depth in D16
(D32 fallback). World positions are reconstructed using the inverse
view-projection matrix. Use the matching `gbuffer.frag` and `deferred.frag`.
The pipeline needs `sampledDepth=1` and a sampled depth image.

The default internal scale is 0.75. Set `ISABELL_GBUFFER_SCALE` to a
value from 0.1 to 1.0. The default logical G-buffer budget is 32 MiB across
swapchain images. Set `ISABELL_GBUFFER_BUDGET_MIB` to change it. The
planner reserves 20% headroom and reduces scale when needed, rounding
extents down to multiples of eight where possible. The estimate excludes
swapchain images, driver overhead and other resources. It is evaluated
when frame resources are created.

```sh
ISABELL_GBUFFER_SCALE=0.65 ISABELL_GBUFFER_BUDGET_MIB=16 \
  ./build/isabell_window_deferred pbr.vert.spv gbuffer.frag.spv post.vert.spv deferred.frag.spv
```

On Radeon Vega 8 the 900x600 window selected a 672x448 G-buffer. Logical
attachment size is 8 bytes per pixel, compared with 16 in the previous packed
layout. Three runs measured 58.45, 59.95 and 59.95 FPS. Device-wide VRAM
peaks were 764.6, 762.1 and 755.1 MiB. Background usage varied, so these
samples cannot isolate the demo's allocation. D16 precision and lower render
resolution can affect image quality. Depth reconstruction adds shader work.
