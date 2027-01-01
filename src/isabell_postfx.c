#include "isabell_postfx.h"
#include <string.h>
_Static_assert(sizeof(IsabellMotionBlurParams)==16,"Motion blur push layout");
IsabellResult isabellCreateMotionBlurDescriptors(const IsabellGraphicsDevice* d,
    IsabellImageView scene,IsabellImageView velocity,IsabellSampler sampler,IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!scene || !velocity || !sampler) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding bindings[2];
    for (uint32_t i=0;i<2;i++) bindings[i]=(IsabellDescriptorSetLayoutBinding){i,
        ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    IsabellResult r=isabellCreateDescriptorResource(d,bindings,2,out);
    if (r!=ISABELL_SUCCESS) return r;
    isabellWriteTextureDescriptor(d,out->set,0,scene,sampler);
    isabellWriteTextureDescriptor(d,out->set,1,velocity,sampler);
    return r;
}
void isabellCmdMotionBlurParams(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,
    const IsabellMotionBlurParams* params) {
    if (cmd && p && p->layout && params)
        isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(*params),params);
}
