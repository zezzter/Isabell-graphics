#include "isabell_pbr_ibl.h"
#include <string.h>
IsabellResult isabellCreateMappedIblDescriptors(const IsabellGraphicsDevice* d,
    const IsabellMappedPbr* m,const IsabellPbrMaps* maps,const IsabellEnvironment* e,
    IsabellDescriptorResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!d || !m || !m->uniform.buffer || !maps || !maps->baseColor || !maps->normal ||
        !maps->orm || !maps->sampler || !e || !e->irradiance.view || !e->specular.view || !e->sampler)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorSetLayoutBinding b[6];
    b[0]=(IsabellDescriptorSetLayoutBinding){0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    for (uint32_t i=1;i<6;i++)
        b[i]=(IsabellDescriptorSetLayoutBinding){i,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    IsabellResult r=isabellCreateDescriptorResource(d,b,6,out);
    if (r!=ISABELL_SUCCESS) return r;
    isabellWriteBufferDescriptor(d,out->set,0,ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,m->uniform.buffer,0,sizeof(IsabellPbrParams));
    isabellWriteTextureDescriptor(d,out->set,1,maps->baseColor,maps->sampler);
    isabellWriteTextureDescriptor(d,out->set,2,maps->normal,maps->sampler);
    isabellWriteTextureDescriptor(d,out->set,3,maps->orm,maps->sampler);
    isabellWriteTextureDescriptor(d,out->set,4,e->irradiance.view,e->sampler);
    isabellWriteTextureDescriptor(d,out->set,5,e->specular.view,e->sampler);
    return r;
}
