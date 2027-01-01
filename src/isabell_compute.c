#include "isabell_compute.h"
#include <string.h>
#include <stdlib.h>

IsabellResult isabellCreatePipelineCacheResource(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* d,
    const void* data,size_t size,IsabellPipelineCache* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=ISABELL_NULL_HANDLE;
    if (!physical || !d || !d->handle || (!data && size) || (data && !size))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (size) {
        IsabellPipelineCacheHeaderVersionOne header;
        if (size<sizeof(header)) return ISABELL_ERROR_INITIALIZATION_FAILED;
        memcpy(&header,data,sizeof(header));
        IsabellPhysicalDeviceProperties props;
        isabellGetPhysicalDeviceProperties(physical,&props);
        if (header.headerSize<sizeof(header) || header.headerSize>size ||
            header.headerVersion!=ISABELL_PIPELINE_CACHE_HEADER_VERSION_ONE ||
            header.vendorID!=props.vendorID || header.deviceID!=props.deviceID ||
            memcmp(header.pipelineCacheUUID,props.pipelineCacheUUID,ISABELL_UUID_SIZE))
            return ISABELL_ERROR_INITIALIZATION_FAILED;
    }
    IsabellPipelineCacheCreateInfo info={0};
    info.sType=ISABELL_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    info.initialDataSize=size; info.pInitialData=data;
    IsabellResult r=isabellCreatePipelineCache(d->handle,&info,NULL,out);
    if (r!=ISABELL_SUCCESS) *out=ISABELL_NULL_HANDLE;
    return r;
}
IsabellResult isabellExportPipelineCache(const IsabellGraphicsDevice* d,IsabellPipelineCache cache,size_t* size,void* data) {
    if (!d || !d->handle || !cache || !size) return ISABELL_ERROR_INITIALIZATION_FAILED;
    return isabellGetPipelineCacheData(d->handle,cache,size,data);
}
void isabellDestroyPipelineCacheResource(const IsabellGraphicsDevice* d,IsabellPipelineCache cache) {
    if (d && d->handle && cache) isabellDestroyPipelineCache(d->handle,cache,NULL);
}
void isabellDestroyComputePipelineResource(const IsabellGraphicsDevice* d,IsabellComputePipeline* p) {
    if (!d || !d->handle || !p) return;
    if (p->pipeline) isabellDestroyPipeline(d->handle,p->pipeline,NULL);
    if (p->layout) isabellDestroyPipelineLayout(d->handle,p->layout,NULL);
    memset(p,0,sizeof(*p));
}
IsabellResult isabellCreateComputePipelineResource(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* d,
    const IsabellComputeDesc* desc,IsabellComputePipeline* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!physical || !d || !d->handle || !desc || !desc->shader ||
        (desc->setLayoutCount && !desc->setLayouts) || (desc->pushConstantCount && !desc->pushConstants))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t count=0; isabellGetPhysicalDeviceQueueFamilyProperties(physical,&count,NULL);
    if (d->graphicsQueueFamily>=count) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellQueueFamilyProperties* queues=calloc(count,sizeof(*queues));
    if (!queues) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    isabellGetPhysicalDeviceQueueFamilyProperties(physical,&count,queues);
    int compute=(queues[d->graphicsQueueFamily].queueFlags & ISABELL_QUEUE_COMPUTE_BIT)!=0;
    free(queues);
    if (!compute) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellPipelineLayoutCreateInfo li={0};
    li.sType=ISABELL_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    li.setLayoutCount=desc->setLayoutCount; li.pSetLayouts=desc->setLayouts;
    li.pushConstantRangeCount=desc->pushConstantCount; li.pPushConstantRanges=desc->pushConstants;
    IsabellResult r=isabellCreatePipelineLayout(d->handle,&li,NULL,&out->layout);
    if (r!=ISABELL_SUCCESS) { out->layout=ISABELL_NULL_HANDLE; return r; }
    IsabellComputePipelineCreateInfo ci={0};
    ci.sType=ISABELL_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    ci.stage.sType=ISABELL_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    ci.stage.stage=ISABELL_SHADER_STAGE_COMPUTE_BIT; ci.stage.module=desc->shader;
    ci.stage.pName=desc->entry?desc->entry:"main"; ci.layout=out->layout; ci.basePipelineIndex=-1;
    r=isabellCreateComputePipelines(d->handle,desc->cache,1,&ci,NULL,&out->pipeline);
    if (r!=ISABELL_SUCCESS) isabellDestroyComputePipelineResource(d,out);
    return r;
}
void isabellCmdDispatchCompute(IsabellCommandBuffer cmd,const IsabellComputePipeline* p,uint32_t x,uint32_t y,uint32_t z) {
    if (!cmd || !p || !p->pipeline || !x || !y || !z) return;
    isabellCmdBindPipeline(cmd,ISABELL_PIPELINE_BIND_POINT_COMPUTE,p->pipeline);
    isabellCmdDispatch(cmd,x,y,z);
}
void isabellCmdComputeToIndirect(IsabellCommandBuffer cmd,IsabellBuffer buffer,IsabellDeviceSize offset,IsabellDeviceSize size) {
    if (!cmd || !buffer || !size) return;
    IsabellBufferMemoryBarrier b={0};
    b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_INDIRECT_COMMAND_READ_BIT;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=buffer; b.offset=offset; b.size=size;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_PIPELINE_STAGE_DRAW_INDIRECT_BIT,
        0,0,NULL,1,&b,0,NULL);
}
