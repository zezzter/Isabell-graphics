#include "isabell_pbr_maps.h"
#include <string.h>
void isabellDestroyMappedPbr(const IsabellGraphicsDevice* d,IsabellMappedPbr* m) {
    if (!m) return;
    isabellDestroyDescriptorResource(d,&m->descriptors);
    isabellDestroyBufferResource(d,&m->uniform);
    memset(m,0,sizeof(*m));
}
IsabellResult isabellCreateMappedPbr(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellPbrParams* params,const IsabellPbrMaps* maps,IsabellMappedPbr* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!maps || !maps->baseColor || !maps->normal || !maps->orm || !maps->sampler)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    /* Reuse the existing material validation and uniform upload. */
    IsabellPbrMaterial base={0};
    IsabellResult r=isabellCreatePbrMaterial(p,d,params,&base);
    if (r!=ISABELL_SUCCESS) return r;
    out->uniform=base.uniform;
    isabellDestroyDescriptorResource(d,&base.descriptors);
    IsabellDescriptorSetLayoutBinding bindings[4]={{0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL}};
    for (uint32_t i=1;i<4;i++) bindings[i]=(IsabellDescriptorSetLayoutBinding){i,
        ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    r=isabellCreateDescriptorResource(d,bindings,4,&out->descriptors);
    if (r!=ISABELL_SUCCESS) { isabellDestroyMappedPbr(d,out); return r; }
    isabellWriteBufferDescriptor(d,out->descriptors.set,0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,out->uniform.buffer,0,sizeof(*params));
    isabellWriteTextureDescriptor(d,out->descriptors.set,1,maps->baseColor,maps->sampler);
    isabellWriteTextureDescriptor(d,out->descriptors.set,2,maps->normal,maps->sampler);
    isabellWriteTextureDescriptor(d,out->descriptors.set,3,maps->orm,maps->sampler);
    return ISABELL_SUCCESS;
}
void isabellCmdBindMappedPbr(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,const IsabellMappedPbr* m) {
    if (m) isabellCmdBindGraphicsDescriptors(cmd,p,0,1,&m->descriptors.set);
}
