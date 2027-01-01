#ifndef ISABELL_COMPUTE_H_
#define ISABELL_COMPUTE_H_
#include "isabell_runtime.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Cache bytes must come from a previous export on the same device/driver.
   A mismatched cache is rejected. Empty input creates a fresh cache. */
IsabellResult isabellCreatePipelineCacheResource(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const void* data,size_t size,IsabellPipelineCache* out);
IsabellResult isabellExportPipelineCache(const IsabellGraphicsDevice* device,IsabellPipelineCache cache,
    size_t* size,void* data);
void isabellDestroyPipelineCacheResource(const IsabellGraphicsDevice* device,IsabellPipelineCache cache);

typedef struct IsabellComputeDesc {
    IsabellShaderModule shader;
    const char* entry;
    uint32_t setLayoutCount;
    const IsabellDescriptorSetLayout* setLayouts;
    uint32_t pushConstantCount;
    const IsabellPushConstantRange* pushConstants;
    IsabellPipelineCache cache;
} IsabellComputeDesc;
typedef struct IsabellComputePipeline {
    IsabellPipelineLayout layout;
    IsabellPipeline pipeline;
} IsabellComputePipeline;
/* The graphics queue must also support compute for dispatch. */
IsabellResult isabellCreateComputePipelineResource(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellComputeDesc* desc,IsabellComputePipeline* out);
void isabellDestroyComputePipelineResource(const IsabellGraphicsDevice* device,IsabellComputePipeline* pipeline);
void isabellCmdDispatchCompute(IsabellCommandBuffer cmd,const IsabellComputePipeline* pipeline,
    uint32_t x,uint32_t y,uint32_t z);
/* Buffer must have STORAGE_BUFFER and INDIRECT_BUFFER usage. */
void isabellCmdComputeToIndirect(IsabellCommandBuffer cmd,IsabellBuffer buffer,IsabellDeviceSize offset,IsabellDeviceSize size);
#ifdef __cplusplus
}
#endif
#endif
