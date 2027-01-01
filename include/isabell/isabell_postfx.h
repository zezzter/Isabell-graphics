#ifndef ISABELL_POSTFX_H_
#define ISABELL_POSTFX_H_
#include "isabell_render.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Motion blur shader set 0: HDR scene at binding 0, UV velocity at binding 1.
   Views and sampler are borrowed and must remain valid while the set is used. */
IsabellResult isabellCreateMotionBlurDescriptors(const IsabellGraphicsDevice* device,
    IsabellImageView scene,IsabellImageView velocity,IsabellSampler sampler,IsabellDescriptorResource* out);
/* Fragment push range 16 bytes. shutter scales velocity, maxUv caps its
   magnitude in UV units, samples is clamped to [1,16] by the shader. */
typedef struct IsabellMotionBlurParams {
    float shutter,maxUv;
    uint32_t samples;
    float padding;
} IsabellMotionBlurParams;
void isabellCmdMotionBlurParams(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    const IsabellMotionBlurParams* params);
#ifdef __cplusplus
}
#endif
#endif
