#ifndef ISABELL_IBL_H_
#define ISABELL_IBL_H_
#include "isabell_pbr.h"
#include "isabell_images.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellEnvironment {
    IsabellImageResource irradiance, specular;
    IsabellSampler sampler;
    uint32_t levels;
} IsabellEnvironment;
/* Bake linear HDR equirectangular RGBA pixels on the CPU. Width and height
   should be modest for runtime use. samples is clamped to [16,1024]. */
IsabellResult isabellCreateEnvironment(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,const float* rgba,uint32_t samples,IsabellEnvironment* out);
void isabellDestroyEnvironment(const IsabellGraphicsDevice* device,IsabellEnvironment* environment);
/* Set 0 bindings 0=material uniform, 1=irradiance, 2=prefiltered specular. */
IsabellResult isabellCreateIblDescriptors(const IsabellGraphicsDevice* device,const IsabellPbrMaterial* material,
    const IsabellEnvironment* environment,IsabellDescriptorResource* out);
#ifdef __cplusplus
}
#endif
#endif
