#ifndef ISABELL_ADVANCED_H_
#define ISABELL_ADVANCED_H_
#include "isabell_descriptors.h"
#include "isabell_compute.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Opt-in Vulkan 1.2 context for descriptor indexing. */
IsabellResult isabellCreateContext12(IsabellContext* context,const char* name);
typedef struct IsabellAdvancedDevice {
    IsabellGraphicsDevice graphics;
    IsabellQueue computeQueue;
    uint32_t computeFamily;
    int separateCompute,bindless;
    uint32_t maxBindlessTextures;
} IsabellAdvancedDevice;
/* Requests a distinct compute family when available. If requireSeparate is set,
   lack of a distinct family returns FEATURE_NOT_PRESENT. Bindless requires
   Vulkan 1.2 and the sampled-image indexing features. */
IsabellResult isabellCreateAdvancedDevice(IsabellPhysicalDevice physical,int requireSeparate,
    int enableBindless,IsabellAdvancedDevice* out);
void isabellDestroyAdvancedDevice(IsabellAdvancedDevice* device);
/* Submit without waiting on the host. Caller owns semaphore and fence lifetimes.
   Resources crossing queue families need concurrent sharing or ownership transfers. */
IsabellResult isabellSubmitCompute(const IsabellAdvancedDevice* device,IsabellCommandBuffer command,
    IsabellSemaphore signal,IsabellFence fence);
IsabellResult isabellCreateAsyncComputePipeline(IsabellPhysicalDevice physical,const IsabellAdvancedDevice* device,
    const IsabellComputeDesc* desc,IsabellComputePipeline* out);
IsabellResult isabellCreateComputeCommands(const IsabellAdvancedDevice* device,IsabellCommands* out);
/* Fixed-capacity sampled texture array. Requires an advanced device with
   bindless enabled. Update only when no submitted work uses the set. */
IsabellResult isabellCreateBindlessTextures(const IsabellAdvancedDevice* device,uint32_t capacity,
    IsabellDescriptorResource* out);
IsabellResult isabellWriteBindlessTexture(const IsabellAdvancedDevice* device,IsabellDescriptorSet set,
    uint32_t capacity,uint32_t index,IsabellImageView view,IsabellSampler sampler);
#ifdef __cplusplus
}
#endif
#endif
