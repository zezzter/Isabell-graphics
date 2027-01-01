#ifndef ISABELL_MSAA_H_
#define ISABELL_MSAA_H_
#include "isabell_render.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellMsaaTarget {
    IsabellImageResource color,depth,resolve;
    IsabellFramebuffer framebuffer;
} IsabellMsaaTarget;
/* Pipeline samples must match; its final layout applies to the resolve image. */
IsabellResult isabellCreateMsaaTarget(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline,uint32_t width,uint32_t height,IsabellFormat colorFormat,
    IsabellFormat depthFormat,IsabellMsaaTarget* out);
void isabellDestroyMsaaTarget(const IsabellGraphicsDevice* device,IsabellMsaaTarget* target);
#ifdef __cplusplus
}
#endif
#endif
