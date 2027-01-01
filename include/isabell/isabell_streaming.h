#ifndef ISABELL_STREAMING_H_
#define ISABELL_STREAMING_H_
#include "isabell_images.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Streams RGBA8 mip uploads from coarse to fine. Memory for the full image
   is allocated up front. Update descriptors when view changes. */
typedef struct IsabellStreamTexture {
    IsabellImageResource image;
    uint32_t width,height,levels,firstResident;
} IsabellStreamTexture;
IsabellResult isabellCreateStreamTexture(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t width,uint32_t height,IsabellStreamTexture* out);
/* Select the finest RGBA8 mip whose upload fits a byte budget. Returns
   levels (no fit) for invalid input or insufficient budget. Does not change
   residency or the full image allocation. */
uint32_t isabellPlanStreamMip(uint32_t width,uint32_t height,uint32_t levels,
    uint32_t requestedMip,uint64_t uploadBudget);
/* Upload the next finer mip, starting with the smallest. Waits for graphics
   queue completion. Do not use the old view in later submissions. */
IsabellResult isabellStreamNextMip(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    IsabellStreamTexture* texture,const void* pixels,size_t bytes);
void isabellDestroyStreamTexture(const IsabellGraphicsDevice* device,IsabellStreamTexture* texture);
#ifdef __cplusplus
}
#endif
#endif
