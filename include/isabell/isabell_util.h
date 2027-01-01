#ifndef ISABELL_UTIL_H_
#define ISABELL_UTIL_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Zero dimensions return zero levels. */
uint32_t isabellMipLevelCount(uint32_t width,uint32_t height);
/* Ceiling division for compute dispatch. Returns zero for a zero group size. */
uint32_t isabellDispatchGroups(uint32_t items,uint32_t groupSize);
/* Scale in (0,1]. Round down to alignment where possible, with a minimum of
   one pixel per axis. Returns zero extent for invalid input. */
IsabellExtent2D isabellRenderExtent(IsabellExtent2D display,float scale,uint32_t alignment);
/* Center an aspect-preserving viewport inside a framebuffer. */
int isabellFitRect(IsabellExtent2D framebuffer,IsabellExtent2D content,IsabellRect2D* out);
/* Normalized sRGB transfer functions. Inputs are clamped to [0,1], NaN is zero. */
float isabellSrgbToLinear(float value);
float isabellLinearToSrgb(float value);
/* Numeric packing: R in bits 0-7, G 8-15, B 16-23, A 24-31. */
uint32_t isabellPackRGBA8(float r,float g,float b,float a);
void isabellUnpackRGBA8(uint32_t packed,float rgba[4]);
#ifdef __cplusplus
}
#endif
#endif
