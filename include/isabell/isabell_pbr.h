#ifndef ISABELL_PBR_H_
#define ISABELL_PBR_H_
#include "isabell_descriptors.h"
#include "isabell_resources.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Linear RGB. Matches the std140 block in pbr.frag. Direction points toward
   the light in world space. Roughness and metallic are in [0,1]. */
typedef struct IsabellPbrParams {
    float baseColor[4];
    float surface[4]; /* metallic, roughness, ambient intensity, reserved */
    float light[4];   /* direction xyz, intensity */
    float eye[4];     /* camera position xyz, reserved */
} IsabellPbrParams;
typedef struct IsabellPbrMaterial {
    IsabellBufferResource uniform;
    IsabellDescriptorResource descriptors;
} IsabellPbrMaterial;
/* Static material. Use set 0 binding 0 in the fragment shader. */
IsabellResult isabellCreatePbrMaterial(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellPbrParams* params,IsabellPbrMaterial* out);
void isabellDestroyPbrMaterial(const IsabellGraphicsDevice* device,IsabellPbrMaterial* material);
void isabellCmdBindPbrMaterial(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    const IsabellPbrMaterial* material);
#ifdef __cplusplus
}
#endif
#endif
