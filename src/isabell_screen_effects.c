#include "isabell_screen_effects.h"
#include <string.h>
_Static_assert(sizeof(IsabellBloomDownParams)==8,"bloom down layout");
_Static_assert(sizeof(IsabellSsgiParams)==16,"SSGI layout");
_Static_assert(sizeof(IsabellFogUniforms)==192,"fog std140 layout");
_Static_assert(sizeof(IsabellSkyParams)==96,"sky push layout");
size_t isabellPlanBloom(uint32_t w,uint32_t h,IsabellBloomLevel* levels,size_t cap) {
    if (!w || !h || !levels) return 0;
    size_t n=0;
    while (n<cap && (w>1 || h>1)) {
        w=w/2+w%2; h=h/2+h%2;
        levels[n++]=(IsabellBloomLevel){w,h};
    }
    return n;
}
static IsabellResult images(const IsabellGraphicsDevice* d,const IsabellImageView* v,
    uint32_t n,IsabellSampler s,IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!d || !v || !s || !n || n>4) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding b[4];
    for (uint32_t i=0;i<n;i++) {
        if (!v[i]) return ISABELL_ERROR_INITIALIZATION_FAILED;
        b[i]=(IsabellDescriptorSetLayoutBinding){i,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    }
    IsabellResult r=isabellCreateDescriptorResource(d,b,n,out);
    if (r==ISABELL_SUCCESS) for (uint32_t i=0;i<n;i++) isabellWriteTextureDescriptor(d,out->set,i,v[i],s);
    return r;
}
IsabellResult isabellCreateBloomDownDescriptors(const IsabellGraphicsDevice* d,IsabellImageView v,IsabellSampler s,IsabellDescriptorResource* out) {
    return images(d,&v,1,s,out);
}
IsabellResult isabellCreateBloomPairDescriptors(const IsabellGraphicsDevice* d,IsabellImageView a,IsabellImageView b,IsabellSampler s,IsabellDescriptorResource* out) {
    IsabellImageView v[2]={a,b}; return images(d,v,2,s,out);
}
IsabellResult isabellCreateSsgiDescriptors(const IsabellGraphicsDevice* d,const IsabellImageView v[4],IsabellSampler s,IsabellDescriptorResource* out) {
    return images(d,v,4,s,out);
}
IsabellResult isabellCreateFogDescriptors(const IsabellGraphicsDevice* d,const IsabellImageView v[4],IsabellSampler s,
    IsabellBuffer buffer,IsabellDeviceSize offset,IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!d || !v || !s || !buffer) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding b[5];
    for (uint32_t i=0;i<4;i++) {
        if (!v[i]) return ISABELL_ERROR_INITIALIZATION_FAILED;
        b[i]=(IsabellDescriptorSetLayoutBinding){i,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    }
    b[4]=(IsabellDescriptorSetLayoutBinding){4,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    IsabellResult r=isabellCreateDescriptorResource(d,b,5,out);
    if (r!=ISABELL_SUCCESS) return r;
    for (uint32_t i=0;i<4;i++) isabellWriteTextureDescriptor(d,out->set,i,v[i],s);
    isabellWriteBufferDescriptor(d,out->set,4,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,buffer,offset,sizeof(IsabellFogUniforms));
    return r;
}
void isabellCmdScreenEffectParams(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,const void* data,uint32_t size) {
    if (cmd && p && p->layout && data && size && size<=128 && size%4==0)
        isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,size,data);
}
