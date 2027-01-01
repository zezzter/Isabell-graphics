#include "isabell_skinning.h"
#include <stddef.h>
_Static_assert(sizeof(IsabellSkinVertex)==64 && sizeof(IsabellSkinnedVertex)==32,"Skin shader layout");
IsabellResult isabellCmdSkinVertices(IsabellCommandBuffer cmd,const IsabellComputePipeline* p,
    IsabellDescriptorSet set,IsabellBuffer output,IsabellDeviceSize bytes,uint32_t count) {
    if (!cmd || !p || !p->pipeline || !p->layout || !set || !output || !count ||
        count>65535u*64u || bytes<(IsabellDeviceSize)count*sizeof(IsabellSkinnedVertex))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferMemoryBarrier b={0};
    b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT;
    b.dstAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=output; b.size=bytes;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        0,0,NULL,1,&b,0,NULL);
    isabellCmdBindDescriptorSets(cmd,ISABELL_PIPELINE_BIND_POINT_COMPUTE,p->layout,0,1,&set,0,NULL);
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_COMPUTE_BIT,0,4,&count);
    isabellCmdDispatchCompute(cmd,p,(count+63)/64,1,1);
    b.srcAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_VERTEX_ATTRIBUTE_READ_BIT;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_PIPELINE_STAGE_VERTEX_INPUT_BIT,
        0,0,NULL,1,&b,0,NULL);
    return ISABELL_SUCCESS;
}
