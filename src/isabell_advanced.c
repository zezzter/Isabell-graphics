#include "isabell_advanced.h"
#include <stdlib.h>
#include <string.h>
IsabellResult isabellCreateContext12(IsabellContext* c,const char* name) {
    if (!c) return ISABELL_ERROR_INITIALIZATION_FAILED;
    c->instance=ISABELL_NULL_HANDLE;
    IsabellApplicationInfo app={0}; app.sType=ISABELL_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName=name?name:"Isabell"; app.apiVersion=ISABELL_API_VERSION_1_2;
    IsabellInstanceCreateInfo info={0}; info.sType=ISABELL_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo=&app;
    return isabellCreateInstance(&info,NULL,&c->instance);
}
IsabellResult isabellCreateAdvancedDevice(IsabellPhysicalDevice physical,int separate,int bindless,
    IsabellAdvancedDevice* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!physical) return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t n=0; isabellGetPhysicalDeviceQueueFamilyProperties(physical,&n,NULL);
    IsabellQueueFamilyProperties* q=calloc(n,sizeof(*q));
    if (!q) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    isabellGetPhysicalDeviceQueueFamilyProperties(physical,&n,q);
    uint32_t g=n,c=n;
    for (uint32_t i=0;i<n;i++) if (q[i].queueCount && (q[i].queueFlags&ISABELL_QUEUE_GRAPHICS_BIT)) {g=i;break;}
    for (uint32_t i=0;i<n;i++) if (i!=g && q[i].queueCount && (q[i].queueFlags&ISABELL_QUEUE_COMPUTE_BIT)) {c=i;break;}
    if (c==n && g<n && (q[g].queueFlags&ISABELL_QUEUE_COMPUTE_BIT)) c=g;
    free(q);
    if (g==n || c==n || (separate && c==g)) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    uint32_t maxTextures=0;
    IsabellPhysicalDeviceDescriptorIndexingFeatures enabled={0};
    if (bindless) {
        IsabellPhysicalDeviceProperties props; isabellGetPhysicalDeviceProperties(physical,&props);
        maxTextures=props.limits.maxPerStageDescriptorSamplers;
        if (props.limits.maxPerStageDescriptorSampledImages<maxTextures) maxTextures=props.limits.maxPerStageDescriptorSampledImages;
        if (props.limits.maxDescriptorSetSamplers<maxTextures) maxTextures=props.limits.maxDescriptorSetSamplers;
        if (props.limits.maxDescriptorSetSampledImages<maxTextures) maxTextures=props.limits.maxDescriptorSetSampledImages;
        if (props.limits.maxPerStageResources<maxTextures) maxTextures=props.limits.maxPerStageResources;
        if (props.apiVersion<ISABELL_API_VERSION_1_2) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        IsabellPhysicalDeviceDescriptorIndexingFeatures supported={0};
        supported.sType=ISABELL_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        IsabellPhysicalDeviceFeatures2 features={0};
        features.sType=ISABELL_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; features.pNext=&supported;
        isabellGetPhysicalDeviceFeatures2(physical,&features);
        if (!supported.shaderSampledImageArrayNonUniformIndexing || !supported.descriptorBindingPartiallyBound ||
            !supported.runtimeDescriptorArray) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        enabled.sType=ISABELL_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        enabled.shaderSampledImageArrayNonUniformIndexing=ISABELL_TRUE;
        enabled.descriptorBindingPartiallyBound=ISABELL_TRUE;
        enabled.runtimeDescriptorArray=ISABELL_TRUE;
    }
    float priority=1;
    IsabellDeviceQueueCreateInfo queues[2]={{0},{0}};
    for (int i=0;i<2;i++) {
        queues[i].sType=ISABELL_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queues[i].queueCount=1; queues[i].pQueuePriorities=&priority;
    }
    queues[0].queueFamilyIndex=g; queues[1].queueFamilyIndex=c;
    IsabellDeviceCreateInfo info={0}; info.sType=ISABELL_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.pNext=bindless?&enabled:NULL; info.queueCreateInfoCount=g==c?1:2; info.pQueueCreateInfos=queues;
    IsabellResult r=isabellCreateDevice(physical,&info,NULL,&out->graphics.handle);
    if (r!=ISABELL_SUCCESS) { memset(out,0,sizeof(*out)); return r; }
    out->graphics.graphicsQueueFamily=g; out->computeFamily=c; out->separateCompute=g!=c; out->bindless=!!bindless; out->maxBindlessTextures=maxTextures;
    isabellGetDeviceQueue(out->graphics.handle,g,0,&out->graphics.graphicsQueue);
    isabellGetDeviceQueue(out->graphics.handle,c,0,&out->computeQueue);
    return ISABELL_SUCCESS;
}
void isabellDestroyAdvancedDevice(IsabellAdvancedDevice* d) {
    if (!d) return;
    isabellDestroyGraphicsDevice(&d->graphics); memset(d,0,sizeof(*d));
}
IsabellResult isabellCreateAsyncComputePipeline(IsabellPhysicalDevice physical,const IsabellAdvancedDevice* d,
    const IsabellComputeDesc* desc,IsabellComputePipeline* out) {
    if (!d || !d->graphics.handle) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphicsDevice compute=d->graphics;
    compute.graphicsQueueFamily=d->computeFamily; compute.graphicsQueue=d->computeQueue;
    return isabellCreateComputePipelineResource(physical,&compute,desc,out);
}
IsabellResult isabellCreateComputeCommands(const IsabellAdvancedDevice* d,IsabellCommands* out) {
    if (!d || !d->graphics.handle) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphicsDevice queueDevice=d->graphics;
    queueDevice.graphicsQueueFamily=d->computeFamily;
    return isabellCreateCommands(&queueDevice,out);
}
IsabellResult isabellSubmitCompute(const IsabellAdvancedDevice* d,IsabellCommandBuffer cmd,
    IsabellSemaphore signal,IsabellFence fence) {
    if (!d || !d->computeQueue || !cmd) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellSubmitInfo info={0}; info.sType=ISABELL_STRUCTURE_TYPE_SUBMIT_INFO;
    info.commandBufferCount=1; info.pCommandBuffers=&cmd;
    if (signal) {info.signalSemaphoreCount=1;info.pSignalSemaphores=&signal;}
    return isabellQueueSubmit(d->computeQueue,1,&info,fence);
}
IsabellResult isabellCreateBindlessTextures(const IsabellAdvancedDevice* d,uint32_t capacity,
    IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!d || !d->graphics.handle || !d->bindless || !capacity || capacity>d->maxBindlessTextures) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellDevice dev=d->graphics.handle;
    IsabellDescriptorSetLayoutBinding binding={0,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,capacity,
        ISABELL_SHADER_STAGE_FRAGMENT_BIT|ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL};
    IsabellDescriptorBindingFlags flag=ISABELL_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    IsabellDescriptorSetLayoutBindingFlagsCreateInfo flags={0};
    flags.sType=ISABELL_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    flags.bindingCount=1; flags.pBindingFlags=&flag;
    IsabellDescriptorSetLayoutCreateInfo li={0}; li.sType=ISABELL_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    li.pNext=&flags; li.bindingCount=1; li.pBindings=&binding;
    IsabellResult r=isabellCreateDescriptorSetLayout(dev,&li,NULL,&out->layout);
    if (r!=ISABELL_SUCCESS) {out->layout=ISABELL_NULL_HANDLE;return r;}
    IsabellDescriptorPoolSize size={ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,capacity};
    IsabellDescriptorPoolCreateInfo pi={0}; pi.sType=ISABELL_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pi.maxSets=1; pi.poolSizeCount=1; pi.pPoolSizes=&size;
    r=isabellCreateDescriptorPool(dev,&pi,NULL,&out->pool);
    if (r!=ISABELL_SUCCESS) {out->pool=ISABELL_NULL_HANDLE;goto fail;}
    IsabellDescriptorSetAllocateInfo ai={0}; ai.sType=ISABELL_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool=out->pool; ai.descriptorSetCount=1; ai.pSetLayouts=&out->layout;
    r=isabellAllocateDescriptorSets(dev,&ai,&out->set);
    if (r==ISABELL_SUCCESS) return r;
    out->set=ISABELL_NULL_HANDLE;
fail:
    isabellDestroyDescriptorResource(&d->graphics,out); return r;
}
IsabellResult isabellWriteBindlessTexture(const IsabellAdvancedDevice* d,IsabellDescriptorSet set,
    uint32_t capacity,uint32_t index,IsabellImageView view,IsabellSampler sampler) {
    if (!d || !d->bindless || !d->graphics.handle || !set || index>=capacity || !view || !sampler)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorImageInfo image={sampler,view,ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    IsabellWriteDescriptorSet w={0}; w.sType=ISABELL_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet=set; w.dstBinding=0; w.dstArrayElement=index; w.descriptorCount=1;
    w.descriptorType=ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo=&image;
    isabellUpdateDescriptorSets(d->graphics.handle,1,&w,0,NULL);
    return ISABELL_SUCCESS;
}
