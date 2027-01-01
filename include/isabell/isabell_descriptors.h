#ifndef ISABELL_DESCRIPTORS_H_
#define ISABELL_DESCRIPTORS_H_
#include "isabell_pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct IsabellDescriptorResource {
    IsabellDescriptorSetLayout layout;
    IsabellDescriptorPool pool;
    IsabellDescriptorSet set;
} IsabellDescriptorResource;
/* Creates one set. Supply unique bindings with descriptorCount > 0. */
IsabellResult isabellCreateDescriptorResource(const IsabellGraphicsDevice* device,
    const IsabellDescriptorSetLayoutBinding* bindings, uint32_t count, IsabellDescriptorResource* out);
void isabellDestroyDescriptorResource(const IsabellGraphicsDevice* device, IsabellDescriptorResource* resource);
void isabellWriteTextureDescriptor(const IsabellGraphicsDevice* device, IsabellDescriptorSet set,
    uint32_t binding, IsabellImageView view, IsabellSampler sampler);
void isabellWriteBufferDescriptor(const IsabellGraphicsDevice* device, IsabellDescriptorSet set,
    uint32_t binding, IsabellDescriptorType type, IsabellBuffer buffer, IsabellDeviceSize offset, IsabellDeviceSize size);
void isabellCmdBindGraphicsDescriptors(IsabellCommandBuffer command, const IsabellGraphicsPipeline* pipeline,
    uint32_t firstSet, uint32_t count, const IsabellDescriptorSet* sets);
#ifdef __cplusplus
}
#endif
#endif
