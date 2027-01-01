#include "isabell_buffer_graph.h"
#include <string.h>
typedef struct State { IsabellPipelineStageFlags stage; IsabellAccessFlags access; int writes; } State;
static const State states[]={
    {ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,0},
    {ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_ACCESS_TRANSFER_READ_BIT,0},
    {ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_ACCESS_TRANSFER_WRITE_BIT,1},
    {ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_ACCESS_SHADER_READ_BIT,0},
    {ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_ACCESS_SHADER_WRITE_BIT,1},
    {ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_ACCESS_SHADER_READ_BIT|ISABELL_ACCESS_SHADER_WRITE_BIT,1},
    {ISABELL_PIPELINE_STAGE_VERTEX_INPUT_BIT,ISABELL_ACCESS_VERTEX_ATTRIBUTE_READ_BIT,0},
    {ISABELL_PIPELINE_STAGE_VERTEX_INPUT_BIT,ISABELL_ACCESS_INDEX_READ_BIT,0},
    {ISABELL_PIPELINE_STAGE_DRAW_INDIRECT_BIT,ISABELL_ACCESS_INDIRECT_COMMAND_READ_BIT,0},
    {ISABELL_PIPELINE_STAGE_ALL_GRAPHICS_BIT|ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_ACCESS_UNIFORM_READ_BIT,0}
};
static int valid(IsabellGraphBufferState s) { return s>=ISABELL_BUFFER_UNDEFINED && s<=ISABELL_BUFFER_UNIFORM; }
IsabellResult isabellCompileBufferGraph(const IsabellBufferPass* p,uint32_t count,uint32_t buffers,IsabellBufferGraph* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || !count || count>64 || !buffers || buffers>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphPass passes[64];
    for (uint32_t i=0;i<count;i++) {
        passes[i]=p[i].pass;
        if (p[i].useCount && !p[i].uses) return ISABELL_ERROR_INITIALIZATION_FAILED;
        uint64_t seen=0;
        for (uint32_t j=0;j<p[i].useCount;j++) {
            IsabellGraphBufferUse u=p[i].uses[j];
            if (u.index>=buffers || !valid(u.entryState) || !valid(u.exitState) ||
                !u.entryState || !u.exitState || (seen & (UINT64_C(1)<<u.index))) return ISABELL_ERROR_INITIALIZATION_FAILED;
            seen |= UINT64_C(1)<<u.index;
        }
    }
    IsabellResult r=isabellCompileRenderGraph(passes,count,&out->order);
    if (r==ISABELL_SUCCESS) out->bufferCount=buffers;
    return r;
}
IsabellResult isabellRecordBufferGraph(IsabellCommandBuffer cmd,const IsabellBufferGraph* g,
    const IsabellBufferPass* p,const IsabellGraphBuffer* buffers) {
    if (!cmd || !g || !p || !buffers || !g->order.count || g->order.count>64 ||
        !g->bufferCount || g->bufferCount>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphBufferState current[64];
    for (uint32_t i=0;i<g->bufferCount;i++) {
        if (!buffers[i].buffer || !buffers[i].size || !valid(buffers[i].initialState)) return ISABELL_ERROR_INITIALIZATION_FAILED;
        current[i]=buffers[i].initialState;
    }
    for (uint32_t k=0;k<g->order.count;k++) {
        uint32_t i=g->order.order[k];
        if (i>=g->order.count || !p[i].pass.record) return ISABELL_ERROR_INITIALIZATION_FAILED;
        for (uint32_t j=0;j<p[i].useCount;j++) {
            IsabellGraphBufferUse u=p[i].uses[j];
            if (u.index>=g->bufferCount || !valid(u.entryState) || !valid(u.exitState) || !u.entryState || !u.exitState)
                return ISABELL_ERROR_INITIALIZATION_FAILED;
            State a=states[current[u.index]],b=states[u.entryState];
            if (current[u.index]!=u.entryState || a.writes || b.writes) {
                IsabellBufferMemoryBarrier barrier={0};
                barrier.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
                barrier.srcAccessMask=a.access; barrier.dstAccessMask=b.access;
                barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
                barrier.buffer=buffers[u.index].buffer; barrier.offset=buffers[u.index].offset; barrier.size=buffers[u.index].size;
                isabellCmdPipelineBarrier(cmd,a.stage,b.stage,0,0,NULL,1,&barrier,0,NULL);
            }
        }
        IsabellResult r=p[i].pass.record(cmd,p[i].pass.data);
        if (r!=ISABELL_SUCCESS) return r;
        for (uint32_t j=0;j<p[i].useCount;j++) current[p[i].uses[j].index]=p[i].uses[j].exitState;
    }
    return ISABELL_SUCCESS;
}
