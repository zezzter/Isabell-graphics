#include "isabell_image_graph.h"
#include <string.h>

typedef struct StateInfo {
    IsabellImageLayout layout;
    IsabellPipelineStageFlags stage;
    IsabellAccessFlags access;
    int writes;
} StateInfo;
static const StateInfo states[]={
    {ISABELL_IMAGE_LAYOUT_UNDEFINED,ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0,0},
    {ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,ISABELL_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        ISABELL_ACCESS_COLOR_ATTACHMENT_READ_BIT|ISABELL_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,1},
    {ISABELL_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        ISABELL_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|ISABELL_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        ISABELL_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|ISABELL_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,1},
    {ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,ISABELL_ACCESS_SHADER_READ_BIT,0},
    {ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_ACCESS_TRANSFER_READ_BIT,0},
    {ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_ACCESS_TRANSFER_WRITE_BIT,1},
    {ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR,ISABELL_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0}
};
static int valid_state(IsabellGraphImageState s) { return s>=ISABELL_GRAPH_UNDEFINED && s<=ISABELL_GRAPH_PRESENT; }
IsabellResult isabellCompileImageGraph(const IsabellImagePass* p,uint32_t count,uint32_t images,IsabellImageGraph* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || !count || count>64 || !images || images>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphPass passes[64];
    for (uint32_t i=0;i<count;i++) {
        passes[i]=p[i].pass;
        if (p[i].useCount && !p[i].uses) return ISABELL_ERROR_INITIALIZATION_FAILED;
        uint64_t seen=0;
        for (uint32_t j=0;j<p[i].useCount;j++) {
            IsabellGraphImageUse u=p[i].uses[j];
            if (u.imageIndex>=images || !valid_state(u.entryState) || !valid_state(u.exitState) ||
                u.entryState==ISABELL_GRAPH_UNDEFINED || u.exitState==ISABELL_GRAPH_UNDEFINED ||
                (seen & (UINT64_C(1)<<u.imageIndex))) return ISABELL_ERROR_INITIALIZATION_FAILED;
            seen |= UINT64_C(1)<<u.imageIndex;
        }
    }
    IsabellResult r=isabellCompileRenderGraph(passes,count,&out->order);
    if (r==ISABELL_SUCCESS) out->imageCount=images;
    return r;
}
IsabellResult isabellRecordImageGraph(IsabellCommandBuffer cmd,const IsabellImageGraph* graph,
    const IsabellImagePass* passes,const IsabellGraphImage* images) {
    if (!cmd || !graph || !passes || !images || !graph->order.count || graph->order.count>64 ||
        !graph->imageCount || graph->imageCount>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellGraphImageState current[64];
    for (uint32_t i=0;i<graph->imageCount;i++) {
        if (!images[i].image || !valid_state(images[i].initialState) ||
            !images[i].range.aspectMask || !images[i].range.levelCount || !images[i].range.layerCount)
            return ISABELL_ERROR_INITIALIZATION_FAILED;
        current[i]=images[i].initialState;
    }
    for (uint32_t k=0;k<graph->order.count;k++) {
        uint32_t index=graph->order.order[k];
        if (index>=graph->order.count || !passes[index].pass.record) return ISABELL_ERROR_INITIALIZATION_FAILED;
        const IsabellImagePass* pass=&passes[index];
        for (uint32_t j=0;j<pass->useCount;j++) {
            IsabellGraphImageUse u=pass->uses[j];
            if (u.imageIndex>=graph->imageCount || !valid_state(u.entryState) || !valid_state(u.exitState))
                return ISABELL_ERROR_INITIALIZATION_FAILED;
            StateInfo src=states[current[u.imageIndex]], dst=states[u.entryState];
            if (current[u.imageIndex]!=u.entryState || src.writes || dst.writes) {
                IsabellImageMemoryBarrier b={0};
                b.sType=ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                b.srcAccessMask=src.access; b.dstAccessMask=dst.access;
                b.oldLayout=src.layout; b.newLayout=dst.layout;
                b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
                b.image=images[u.imageIndex].image; b.subresourceRange=images[u.imageIndex].range;
                isabellCmdPipelineBarrier(cmd,src.stage,dst.stage,0,0,NULL,0,NULL,1,&b);
            }
        }
        IsabellResult r=pass->pass.record(cmd,pass->pass.data);
        if (r!=ISABELL_SUCCESS) return r;
        for (uint32_t j=0;j<pass->useCount;j++) current[pass->uses[j].imageIndex]=pass->uses[j].exitState;
    }
    return ISABELL_SUCCESS;
}
