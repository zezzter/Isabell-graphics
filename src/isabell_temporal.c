#include "isabell_temporal.h"
#include <string.h>
_Static_assert(sizeof(IsabellTemporalParams)==32,"Temporal push layout");
void isabellDestroyTemporalHistory(const IsabellGraphicsDevice* d,IsabellTemporalHistory* h) {
    if (!h) return;
    for (int i=0;i<2;i++) isabellDestroyRenderTarget(d,&h->targets[i]);
    memset(h,0,sizeof(*h));
}
IsabellResult isabellCreateTemporalHistory(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* pipeline,uint32_t w,uint32_t h,IsabellFormat format,IsabellTemporalHistory* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!pipeline || pipeline->hasDepth || pipeline->colorCount!=1) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (int i=0;i<2;i++) {
        IsabellResult r=isabellCreateRenderTarget(p,d,pipeline,w,h,format,ISABELL_FORMAT_UNDEFINED,&out->targets[i]);
        if (r!=ISABELL_SUCCESS) { isabellDestroyTemporalHistory(d,out); return r; }
    }
    return ISABELL_SUCCESS;
}
void isabellInvalidateTemporalHistory(IsabellTemporalHistory* h) { if (h) {h->valid=0;h->frame=0;} }
static float halton(uint32_t index,uint32_t base) {
    float f=1,r=0;
    while (index) { f/=(float)base; r+=f*(float)(index%base); index/=base; }
    return r;
}
void isabellTemporalJitter(uint32_t frame,float* x,float* y) {
    /* Eight samples repeat, avoiding large indices and preserving precision. */
    uint32_t index=frame%8+1;
    if (x) *x=halton(index,2)-0.5f;
    if (y) *y=halton(index,3)-0.5f;
}
void isabellAdvanceTemporalHistory(IsabellTemporalHistory* h) {
    if (!h || !h->targets[0].color.image || !h->targets[1].color.image) return;
    h->readIndex^=1u; h->frame=(h->frame+1)%8; h->valid=1;
}
IsabellResult isabellCreateTemporalDescriptors(const IsabellGraphicsDevice* d,
    IsabellImageView current,IsabellImageView previous,IsabellImageView velocity,
    IsabellSampler sampler,IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!current || !previous || !velocity || !sampler) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding b[3];
    for (uint32_t i=0;i<3;i++) b[i]=(IsabellDescriptorSetLayoutBinding){i,
        ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    IsabellResult r=isabellCreateDescriptorResource(d,b,3,out);
    if (r!=ISABELL_SUCCESS) return r;
    isabellWriteTextureDescriptor(d,out->set,0,current,sampler);
    isabellWriteTextureDescriptor(d,out->set,1,previous,sampler);
    isabellWriteTextureDescriptor(d,out->set,2,velocity,sampler);
    return r;
}
void isabellCmdTemporalParams(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,
    const IsabellTemporalParams* params) {
    if (cmd && p && p->layout && params)
        isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(*params),params);
}
