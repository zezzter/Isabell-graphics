#ifndef ISABELL_PBR_MAPS_H_
#define ISABELL_PBR_MAPS_H_
#include "isabell_pbr.h"
#include "isabell_images.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Borrowed image views and sampler. Base color is sampled in linear space,
   normally through an sRGB image view. Normal and ORM maps must be linear.
   ORM channels are occlusion, roughness, metallic. */
typedef struct IsabellPbrMaps {
    IsabellImageView baseColor,normal,orm;
    IsabellSampler sampler;
} IsabellPbrMaps;
typedef struct IsabellMappedPbr {
    IsabellBufferResource uniform;
    IsabellDescriptorResource descriptors;
} IsabellMappedPbr;
/* Set 0 bindings 0=material uniform, 1=base color, 2=normal, 3=ORM.
   Images and sampler remain owned by the caller and must outlive the set. */
IsabellResult isabellCreateMappedPbr(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellPbrParams* params,const IsabellPbrMaps* maps,IsabellMappedPbr* out);
void isabellDestroyMappedPbr(const IsabellGraphicsDevice* device,IsabellMappedPbr* material);
void isabellCmdBindMappedPbr(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    const IsabellMappedPbr* material);
#ifdef __cplusplus
}
#endif
#endif
