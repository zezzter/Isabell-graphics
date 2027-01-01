#ifndef ISABELL_PBR_IBL_H_
#define ISABELL_PBR_IBL_H_
#include "isabell_pbr_maps.h"
#include "isabell_ibl.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Set 0: material UBO, base, normal, ORM, irradiance, specular.
   All resources are borrowed and must outlive the descriptor set. */
IsabellResult isabellCreateMappedIblDescriptors(const IsabellGraphicsDevice* device,
    const IsabellMappedPbr* material,const IsabellPbrMaps* maps,
    const IsabellEnvironment* environment,IsabellDescriptorResource* out);
#ifdef __cplusplus
}
#endif
#endif
