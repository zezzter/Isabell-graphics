#include "isabell_pbr.h"
#include <string.h>
#include <math.h>
_Static_assert(sizeof(IsabellPbrParams)==64,"PBR uniform must match std140");
void isabellDestroyPbrMaterial(const IsabellGraphicsDevice* d,IsabellPbrMaterial* m) {
    if (!m) return;
    isabellDestroyDescriptorResource(d,&m->descriptors);
    isabellDestroyBufferResource(d,&m->uniform);
    memset(m,0,sizeof(*m));
}
IsabellResult isabellCreatePbrMaterial(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellPbrParams* params,IsabellPbrMaterial* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!params || !(params->surface[0]>=0 && params->surface[0]<=1) ||
        !(params->surface[1]>=0 && params->surface[1]<=1) || !(params->surface[2]>=0) ||
        !(params->light[3]>=0)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (unsigned i=0;i<4;i++)
        if (!isfinite(params->baseColor[i]) || !isfinite(params->surface[i]) ||
            !isfinite(params->light[i]) || !isfinite(params->eye[i])) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellResult r=isabellCreateBufferResource(p,d,sizeof(*params),ISABELL_BUFFER_USAGE_UNIFORM_BUFFER_BIT,params,&out->uniform);
    if (r!=ISABELL_SUCCESS) return r;
    IsabellDescriptorSetLayoutBinding binding={0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    r=isabellCreateDescriptorResource(d,&binding,1,&out->descriptors);
    if (r!=ISABELL_SUCCESS) { isabellDestroyPbrMaterial(d,out); return r; }
    isabellWriteBufferDescriptor(d,out->descriptors.set,0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,out->uniform.buffer,0,sizeof(*params));
    return r;
}
void isabellCmdBindPbrMaterial(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,const IsabellPbrMaterial* m) {
    if (m) isabellCmdBindGraphicsDescriptors(cmd,p,0,1,&m->descriptors.set);
}
