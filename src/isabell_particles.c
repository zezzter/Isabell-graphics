#include "isabell_particles.h"
#include "isabell_util.h"
#include <string.h>
_Static_assert(sizeof(IsabellParticle)==32 && sizeof(IsabellParticleStep)==48,"Particle shader layout");
IsabellResult isabellCmdStepParticles(IsabellCommandBuffer cmd,const IsabellComputePipeline* p,
    IsabellDescriptorSet set,IsabellBuffer output,const IsabellParticleStep* step) {
    if (!cmd || !p || !p->pipeline || !p->layout || !set || !output || !step ||
        !step->count || step->count>65535u*64u || !(step->deltaSeconds>=0) ||
        !(step->originLifetime[3]>0) || !(step->spread>=0)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferMemoryBarrier b={0}; b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT;
    b.dstAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=output; b.size=(IsabellDeviceSize)step->count*sizeof(IsabellParticle);
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        0,0,NULL,1,&b,0,NULL);
    isabellCmdBindDescriptorSets(cmd,ISABELL_PIPELINE_BIND_POINT_COMPUTE,p->layout,0,1,&set,0,NULL);
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_COMPUTE_BIT,0,sizeof(*step),step);
    isabellCmdDispatchCompute(cmd,p,isabellDispatchGroups(step->count,64),1,1);
    b.srcAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_SHADER_READ_BIT;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
        ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT|ISABELL_PIPELINE_STAGE_VERTEX_SHADER_BIT,0,0,NULL,1,&b,0,NULL);
    return ISABELL_SUCCESS;
}
void isabellCmdDrawParticles(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,
    IsabellDescriptorSet set,const IsabellMat4* vp,float size,uint32_t count) {
    if (!cmd || !p || !p->layout || !set || !vp || !(size>0) || !count) return;
    struct { IsabellMat4 vp; float params[4]; } pc={*vp,{size,0,0,0}};
    isabellCmdBindDescriptorSets(cmd,ISABELL_PIPELINE_BIND_POINT_GRAPHICS,p->layout,0,1,&set,0,NULL);
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(pc),&pc);
    isabellCmdDrawVertices(cmd,p,6,count);
}
