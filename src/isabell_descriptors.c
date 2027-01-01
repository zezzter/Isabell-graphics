#include "isabell_descriptors.h"
#include <stdlib.h>
#include <string.h>

void isabellDestroyDescriptorResource(const IsabellGraphicsDevice* d, IsabellDescriptorResource* out) {
    if (!d || !d->handle || !out) return;
    if (out->pool) isabellDestroyDescriptorPool(d->handle, out->pool, NULL);
    if (out->layout) isabellDestroyDescriptorSetLayout(d->handle, out->layout, NULL);
    memset(out, 0, sizeof(*out));
}

IsabellResult isabellCreateDescriptorResource(const IsabellGraphicsDevice* d,
    const IsabellDescriptorSetLayoutBinding* bindings, uint32_t count, IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!d || !d->handle || !bindings || !count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorPoolSize* sizes = calloc(count, sizeof(*sizes));
    if (!sizes) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    uint32_t sizeCount=0;
    for (uint32_t i = 0; i < count; ++i) {
        if (!bindings[i].descriptorCount || bindings[i].pImmutableSamplers) {
            free(sizes); return ISABELL_ERROR_INITIALIZATION_FAILED;
        }
        uint32_t j=0;
        while (j<sizeCount && sizes[j].type!=bindings[i].descriptorType) ++j;
        if (j==sizeCount) { sizes[j].type=bindings[i].descriptorType; ++sizeCount; }
        if (UINT32_MAX-sizes[j].descriptorCount<bindings[i].descriptorCount) {
            free(sizes); return ISABELL_ERROR_INITIALIZATION_FAILED;
        }
        sizes[j].descriptorCount+=bindings[i].descriptorCount;
    }
    IsabellDescriptorSetLayoutCreateInfo li = {0};
    li.sType = ISABELL_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    li.bindingCount = count; li.pBindings = bindings;
    IsabellResult r = isabellCreateDescriptorSetLayout(d->handle, &li, NULL, &out->layout);
    if (r != ISABELL_SUCCESS) { out->layout = ISABELL_NULL_HANDLE; goto done; }
    IsabellDescriptorPoolCreateInfo pi = {0};
    pi.sType = ISABELL_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pi.maxSets = 1; pi.poolSizeCount = sizeCount; pi.pPoolSizes = sizes;
    r = isabellCreateDescriptorPool(d->handle, &pi, NULL, &out->pool);
    if (r != ISABELL_SUCCESS) { out->pool = ISABELL_NULL_HANDLE; goto done; }
    IsabellDescriptorSetAllocateInfo ai = {0};
    ai.sType = ISABELL_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool = out->pool; ai.descriptorSetCount = 1; ai.pSetLayouts = &out->layout;
    r = isabellAllocateDescriptorSets(d->handle, &ai, &out->set);
    if (r != ISABELL_SUCCESS) out->set = ISABELL_NULL_HANDLE;
done:
    free(sizes);
    if (r != ISABELL_SUCCESS) isabellDestroyDescriptorResource(d, out);
    return r;
}

void isabellWriteTextureDescriptor(const IsabellGraphicsDevice* d, IsabellDescriptorSet set,
    uint32_t binding, IsabellImageView view, IsabellSampler sampler) {
    if (!d || !d->handle || !set || !view || !sampler) return;
    IsabellDescriptorImageInfo image = {sampler, view, ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    IsabellWriteDescriptorSet write = {0};
    write.sType = ISABELL_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; write.dstSet = set;
    write.dstBinding = binding; write.descriptorCount = 1;
    write.descriptorType = ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; write.pImageInfo = &image;
    isabellUpdateDescriptorSets(d->handle, 1, &write, 0, NULL);
}

void isabellWriteBufferDescriptor(const IsabellGraphicsDevice* d, IsabellDescriptorSet set,
    uint32_t binding, IsabellDescriptorType type, IsabellBuffer buffer, IsabellDeviceSize offset, IsabellDeviceSize size) {
    if (!d || !d->handle || !set || !buffer ||
        (type != ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER && type != ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER)) return;
    IsabellDescriptorBufferInfo info = {buffer, offset, size};
    IsabellWriteDescriptorSet write = {0};
    write.sType = ISABELL_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; write.dstSet = set;
    write.dstBinding = binding; write.descriptorCount = 1; write.descriptorType = type; write.pBufferInfo = &info;
    isabellUpdateDescriptorSets(d->handle, 1, &write, 0, NULL);
}

void isabellCmdBindGraphicsDescriptors(IsabellCommandBuffer cmd, const IsabellGraphicsPipeline* p,
    uint32_t first, uint32_t count, const IsabellDescriptorSet* sets) {
    if (cmd && p && p->layout && count && sets)
        isabellCmdBindDescriptorSets(cmd, ISABELL_PIPELINE_BIND_POINT_GRAPHICS, p->layout, first, count, sets, 0, NULL);
}
