#ifndef ISABELL_MOTION_H_
#define ISABELL_MOTION_H_
#include "isabell_render.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Create a single-sample RG16_SFLOAT render target with a depth attachment.
   Shader inputs location 0 current position and location 1 previous position.
   Rigid meshes can bind the same position for both attributes. */
IsabellResult isabellCreateMotionTarget(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline,uint32_t width,uint32_t height,IsabellRenderTarget* out);
/* Push two column-major MVP matrices, current then previous. Supply unjittered
   matrices for stable velocities. On camera cuts pass current for both. */
void isabellCmdMotionConstants(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    const IsabellMat4* current,const IsabellMat4* previous);
#ifdef __cplusplus
}
#endif
#endif
