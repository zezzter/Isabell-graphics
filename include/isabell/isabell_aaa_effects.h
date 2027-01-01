#ifndef ISABELL_AAA_EFFECTS_H_
#define ISABELL_AAA_EFFECTS_H_
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellHiZLevel { uint32_t width,height; } IsabellHiZLevel;
/* Includes base level. Vulkan mip dimensions halve with floor, down to 1x1. */
size_t isabellPlanHiZ(uint32_t width,uint32_t height,IsabellHiZLevel* levels,size_t capacity);
typedef struct IsabellHiZCullParams { uint32_t count,levels,reversed; float bias; } IsabellHiZCullParams;
typedef struct IsabellExposureParams {
    float minLog,maxLog,key,minExposure,maxExposure,brightenRate,darkenRate,dt;
} IsabellExposureParams;
typedef struct IsabellContactShadowParams {
    float toLight[4],lengthView,thickness,bias;
    uint32_t steps;
} IsabellContactShadowParams;
/* CPU reference for the GPU histogram adaptation pass. Bin 0 is ignored.
   Empty histograms retain previous exposure. Returns 0 for invalid inputs. */
int isabellAdaptExposure(const uint32_t bins[256],const IsabellExposureParams* params,
    float previous,float* exposure);
#ifdef __cplusplus
}
#endif
#endif
