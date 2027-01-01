#include "isabell_culling.h"
#include <string.h>
_Static_assert(sizeof(IsabellFrustum)==96,"Frustum must match six vec4 planes");

static IsabellBufferMemoryBarrier barrier(IsabellBuffer buffer,IsabellDeviceSize offset,IsabellDeviceSize size,
    IsabellAccessFlags src,IsabellAccessFlags dst) {
    IsabellBufferMemoryBarrier b={0};
    b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=src; b.dstAccessMask=dst;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=buffer; b.offset=offset; b.size=size; return b;
}
IsabellResult isabellCmdCullSpheres(IsabellCommandBuffer cmd,const IsabellComputePipeline* pipeline,
    IsabellDescriptorSet set,const IsabellFrustum* frustum,uint32_t count,const IsabellCullingBuffers* buffers) {
    if (!cmd || !pipeline || !pipeline->pipeline || !pipeline->layout || !set || !frustum || !buffers ||
        !buffers->visible || !buffers->indirect || buffers->indirectOffset%4 || buffers->visibleOffset%4 ||
        count>65535u*64u) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferMemoryBarrier before=barrier(buffers->indirect,buffers->indirectOffset,
        sizeof(IsabellDrawIndexedIndirectCommand),ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT,
        ISABELL_ACCESS_TRANSFER_WRITE_BIT);
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        0,0,NULL,1,&before,0,NULL);
    isabellCmdFillBuffer(cmd,buffers->indirect,buffers->indirectOffset+4,4,0);
    IsabellBufferMemoryBarrier ready[2]={
        barrier(buffers->indirect,buffers->indirectOffset,sizeof(IsabellDrawIndexedIndirectCommand),
            ISABELL_ACCESS_TRANSFER_WRITE_BIT,ISABELL_ACCESS_SHADER_READ_BIT|ISABELL_ACCESS_SHADER_WRITE_BIT),
        barrier(buffers->visible,buffers->visibleOffset,(IsabellDeviceSize)(count?count:1)*sizeof(uint32_t),
            ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT,ISABELL_ACCESS_SHADER_WRITE_BIT)};
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        0,0,NULL,2,ready,0,NULL);
    if (count) {
        struct { IsabellFrustum frustum; uint32_t count; } push={*frustum,count};
        isabellCmdBindDescriptorSets(cmd,ISABELL_PIPELINE_BIND_POINT_COMPUTE,pipeline->layout,0,1,&set,0,NULL);
        isabellCmdPushConstants(cmd,pipeline->layout,ISABELL_SHADER_STAGE_COMPUTE_BIT,0,100,&push);
        isabellCmdDispatchCompute(cmd,pipeline,(count+63)/64,1,1);
    }
    IsabellBufferMemoryBarrier after[2]={
        barrier(buffers->indirect,buffers->indirectOffset,sizeof(IsabellDrawIndexedIndirectCommand),
            ISABELL_ACCESS_SHADER_WRITE_BIT|ISABELL_ACCESS_TRANSFER_WRITE_BIT,ISABELL_ACCESS_INDIRECT_COMMAND_READ_BIT),
        barrier(buffers->visible,buffers->visibleOffset,(IsabellDeviceSize)(count?count:1)*sizeof(uint32_t),
            ISABELL_ACCESS_SHADER_WRITE_BIT,ISABELL_ACCESS_SHADER_READ_BIT)};
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT|ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_DRAW_INDIRECT_BIT|ISABELL_PIPELINE_STAGE_VERTEX_SHADER_BIT,
        0,0,NULL,2,after,0,NULL);
    return ISABELL_SUCCESS;
}
