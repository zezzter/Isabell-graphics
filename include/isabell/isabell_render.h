#ifndef ISABELL_RENDER_H_
#define ISABELL_RENDER_H_
#include "isabell_pipeline.h"
#include "isabell_images.h"
#include "isabell_descriptors.h"
#include "isabell_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Owns a sampled color image and framebuffer, optionally a depth image. */
typedef struct IsabellRenderTarget {
    IsabellImageResource color, depth;
    IsabellFramebuffer framebuffer;
    uint32_t width, height;
} IsabellRenderTarget;
/* Pipeline must use SHADER_READ_ONLY_OPTIMAL as finalLayout. */
IsabellResult isabellCreateRenderTarget(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline, uint32_t width, uint32_t height,
    IsabellFormat colorFormat, IsabellFormat depthFormat, IsabellRenderTarget* out);
void isabellDestroyRenderTarget(const IsabellGraphicsDevice* device, IsabellRenderTarget* target);
/* Shadow maps store light-space depth in an R32 float color image, with a
   separate depth attachment for visibility. Use a matching depth-enabled
   pipeline whose final layout is SHADER_READ_ONLY_OPTIMAL. */
IsabellResult isabellCreateShadowTarget(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline, uint32_t size, IsabellRenderTarget* out);
void isabellCmdBeginShadowPass(IsabellCommandBuffer cmd, const IsabellGraphicsPipeline* pipeline,
    const IsabellRenderTarget* target);
/* Center is in world pixels, zoom > 0, rotation in radians. */
typedef struct IsabellCamera2D { float centerX, centerY, zoom, rotation; } IsabellCamera2D;
IsabellMat4 isabellCamera2DMatrix(IsabellCamera2D camera, float viewportWidth, float viewportHeight);
IsabellMat4 isabellMatOrthographic(float left, float right, float top, float bottom, float nearPlane, float farPlane);
/* Clip to the framebuffer bounds. Returns zero for an empty rectangle. */
int isabellCmdClipRect(IsabellCommandBuffer cmd, int32_t x, int32_t y, uint32_t width, uint32_t height,
    uint32_t framebufferWidth, uint32_t framebufferHeight);
void isabellCmdDrawMeshInstances(IsabellCommandBuffer cmd, uint32_t indexCount, uint32_t instanceCount,
    uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance);
/* A material refers to a descriptor set and a fragment-stage vec4 tint range. */
typedef struct IsabellMaterial {
    IsabellDescriptorSet set;
    float tint[4];
} IsabellMaterial;
void isabellCmdBindMaterial(IsabellCommandBuffer cmd, const IsabellGraphicsPipeline* pipeline,
    const IsabellMaterial* material, uint32_t setIndex, uint32_t tintOffset);
#ifdef __cplusplus
}
#endif
#endif
