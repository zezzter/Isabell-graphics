#ifndef ISABELL_IMAGES_H_
#define ISABELL_IMAGES_H_
#include "isabell_runtime.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct IsabellImageResource {
    IsabellImage image;
    IsabellDeviceMemory memory;
    IsabellImageView view;
} IsabellImageResource;

/* GPU work using the resource must be complete before destruction. */
IsabellResult isabellCreateDepthImage(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    uint32_t width, uint32_t height, IsabellFormat format, IsabellImageResource* out);
/* Depth attachment also usable as a sampled image. */
IsabellResult isabellCreateSampledDepthImage(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,IsabellFormat format,IsabellImageResource* out);
IsabellResult isabellCreateMultisampleImage(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,IsabellFormat format,IsabellSampleCountFlagBits samples,int depth,IsabellImageResource* out);
/* A sampled color attachment for offscreen passes and render textures. */
IsabellResult isabellCreateRenderImage(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    uint32_t width, uint32_t height, IsabellFormat format, IsabellImageResource* out);
/* Batch color images share one device-local allocation. Images have no
   individual memory ownership. Destroy them with isabellDestroyImageArena.
   At most 64 images; all must share a compatible memory type. */
typedef struct IsabellRenderImageSpec { uint32_t width,height; IsabellFormat format; } IsabellRenderImageSpec;
typedef struct IsabellImageArena { IsabellDeviceMemory memory; IsabellDeviceSize bytes; } IsabellImageArena;
IsabellResult isabellCreateImageArena(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellRenderImageSpec* specs,uint32_t count,IsabellDeviceSize limit,
    IsabellImageResource* images,IsabellImageArena* arena);
void isabellDestroyImageArena(const IsabellGraphicsDevice* device,IsabellImageResource* images,
    uint32_t count,IsabellImageArena* arena);
/* Allocate an RGBA8 image for queued uploads. Initially UNDEFINED.
   Includes sampled, transfer source and transfer destination usage. */
IsabellResult isabellCreateUploadImage(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,int srgb,IsabellImageResource* out);
/* Uploads tightly packed RGBA8 pixels and waits for the graphics queue. */
IsabellResult isabellCreateTextureRGBA8(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    uint32_t width, uint32_t height, const void* pixels, size_t bytes, IsabellImageResource* out);
/* Uploads tightly packed RGBA float levels, largest first. Each level is
   max(1,width>>level) by max(1,height>>level). */
IsabellResult isabellCreateTextureRGBA32FLevels(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,uint32_t levels,const float* pixels,size_t bytes,IsabellImageResource* out);
/* Uploads sRGB-encoded RGB with linear alpha. Sampling decodes RGB to linear. */
IsabellResult isabellCreateTextureSrgba8(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,const void* pixels,size_t bytes,IsabellImageResource* out);
/* Generates a full mip chain. Requires linear blit support for RGBA8. */
IsabellResult isabellCreateMipTextureRGBA8(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    uint32_t width, uint32_t height, const void* pixels, size_t bytes, uint32_t* mipLevels, IsabellImageResource* out);
void isabellDestroyImageResource(const IsabellGraphicsDevice* device, IsabellImageResource* image);
/* Linear or nearest filtering, clamp to edge, one mip level. */
IsabellResult isabellCreateSamplerResource(const IsabellGraphicsDevice* device, IsabellFilter filter, IsabellSampler* out);
IsabellResult isabellCreateMipSampler(const IsabellGraphicsDevice* device, IsabellFilter filter,
    uint32_t mipLevels, IsabellSampler* out);
void isabellDestroySamplerResource(const IsabellGraphicsDevice* device, IsabellSampler sampler);
#ifdef __cplusplus
}
#endif
#endif
