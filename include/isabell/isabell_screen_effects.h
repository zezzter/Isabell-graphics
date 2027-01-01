#ifndef ISABELL_SCREEN_EFFECTS_H_
#define ISABELL_SCREEN_EFFECTS_H_
#include "isabell_render.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Layouts match the corresponding example shaders. Create graphics pipelines
   with matching push ranges and descriptor layouts. All resources are borrowed. */
typedef struct IsabellBloomDownParams { float threshold; uint32_t extractBright; } IsabellBloomDownParams;
typedef struct IsabellBloomUpParams { float scatter; } IsabellBloomUpParams;
typedef struct IsabellBloomCompositeParams { float intensity, exposure; } IsabellBloomCompositeParams;
typedef struct IsabellSsgiParams { float radiusPixels, maxDistance, intensity; uint32_t frame; } IsabellSsgiParams;
/* Fog uses a std140 uniform buffer: two column-major matrices followed by
   cameraDensity, lightDirectionG, ambient and lightColor (four vec4s). */
typedef struct IsabellFogUniforms {
    float worldToVolume[16], worldToLight[16];
    float cameraDensity[4], lightDirectionG[4], ambient[4], lightColor[4];
} IsabellFogUniforms;
/* Sky uses a mat4 and two vec4s. */
typedef struct IsabellSkyParams { float inverseViewProjection[16], camera[4], sun[4]; } IsabellSkyParams;
typedef struct IsabellBloomLevel { uint32_t width, height; } IsabellBloomLevel;
/* Plan half-resolution levels, stopping at 1x1 or capacity. Returns count.
   No allocation or GPU work is performed. */
size_t isabellPlanBloom(uint32_t width,uint32_t height,IsabellBloomLevel* levels,size_t capacity);
/* Shader bindings: bloom down [source], up [low,high], composite [scene,bloom];
   SSGI [position,normal,albedo,direct]; fog [scene,world position,3D density,
   light depth] plus uniform buffer at binding 4. Sky requires no descriptors.
   One sampler is used for all images. Destroy with isabellDestroyDescriptorResource. */
IsabellResult isabellCreateBloomDownDescriptors(const IsabellGraphicsDevice*,IsabellImageView,IsabellSampler,IsabellDescriptorResource*);
IsabellResult isabellCreateBloomPairDescriptors(const IsabellGraphicsDevice*,IsabellImageView,IsabellImageView,IsabellSampler,IsabellDescriptorResource*);
IsabellResult isabellCreateSsgiDescriptors(const IsabellGraphicsDevice*,const IsabellImageView views[4],IsabellSampler,IsabellDescriptorResource*);
IsabellResult isabellCreateFogDescriptors(const IsabellGraphicsDevice*,const IsabellImageView views[4],IsabellSampler,
    IsabellBuffer uniforms,IsabellDeviceSize offset,IsabellDescriptorResource*);
/* Push the exact shader parameter structure. Pipeline range must match size. */
void isabellCmdScreenEffectParams(IsabellCommandBuffer,const IsabellGraphicsPipeline*,const void*,uint32_t size);
#ifdef __cplusplus
}
#endif
#endif
