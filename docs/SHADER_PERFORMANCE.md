# Shader performance

The deferred shader uses fixed AO offsets and transforms each reflection ray
once. Screen-space GI rotates a precomputed sample disk. Clustered lighting
rejects lights using squared distances before normalizing. PBR shaders use
multiplications for fixed fifth and fourth powers.

Floating-point rounding can differ slightly. Screen-space effects remain
approximate and depend on the scene. Use GPU timestamps and image comparisons
on target hardware before drawing conclusions about performance. Window
present rates can be limited by FIFO vsync. Linux AMD sysfs VRAM counters
cover the entire device and can include other applications.

## Radeon Vega 8 window test

On the Ryzen 5 2500U, the 900x600 deferred demo was measured three times
per version, with 60 warmup frames and 300 measured frames per run.

| Version | FPS runs | Device VRAM peaks (MiB) |
|---|---|---|
| Previous | 59.02, 58.83, 59.94 | 808.2, 802.5, 819.4 |
| Updated | 59.61, 59.96, 58.83 | 815.6, 814.3, 809.5 |

Both versions were near the 60 Hz presentation limit. These measurements
cannot establish a GPU speedup. VRAM peaks are device-wide sysfs samples,
and background usage varied between runs. Use GPU timestamps and controlled
offscreen runs for a precise shader cost comparison.
