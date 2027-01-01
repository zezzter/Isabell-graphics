#include "isabell_msaa.h"
#include <string.h>
void isabellDestroyMsaaTarget(const IsabellGraphicsDevice* d,IsabellMsaaTarget* t) {
    if (!t) return;
    isabellDestroyColorFramebuffer(d,t->framebuffer);
    isabellDestroyImageResource(d,&t->depth); isabellDestroyImageResource(d,&t->color);
    isabellDestroyImageResource(d,&t->resolve); memset(t,0,sizeof(*t));
}
IsabellResult isabellCreateMsaaTarget(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* pipeline,uint32_t w,uint32_t h,IsabellFormat color,IsabellFormat depth,IsabellMsaaTarget* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || !d || !d->handle || !pipeline || !pipeline->renderPass ||
        pipeline->samples==ISABELL_SAMPLE_COUNT_1_BIT || (!!pipeline->hasDepth != (depth!=ISABELL_FORMAT_UNDEFINED)))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellPhysicalDeviceProperties props; isabellGetPhysicalDeviceProperties(p,&props);
    if (!(props.limits.framebufferColorSampleCounts & pipeline->samples) ||
        (pipeline->hasDepth && !(props.limits.framebufferDepthSampleCounts & pipeline->samples)))
        return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellResult r=isabellCreateMultisampleImage(p,d,w,h,color,pipeline->samples,0,&out->color);
    if (r==ISABELL_SUCCESS && pipeline->hasDepth)
        r=isabellCreateMultisampleImage(p,d,w,h,depth,pipeline->samples,1,&out->depth);
    if (r==ISABELL_SUCCESS) r=isabellCreateRenderImage(p,d,w,h,color,&out->resolve);
    if (r!=ISABELL_SUCCESS) goto fail;
    IsabellImageView views[3]={out->color.view,out->depth.view,out->resolve.view};
    if (!pipeline->hasDepth) views[1]=out->resolve.view;
    IsabellFramebufferCreateInfo info={0};
    info.sType=ISABELL_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO; info.renderPass=pipeline->renderPass;
    info.attachmentCount=pipeline->hasDepth?3:2; info.pAttachments=views;
    info.width=w; info.height=h; info.layers=1;
    r=isabellCreateFramebuffer(d->handle,&info,NULL,&out->framebuffer);
    if (r==ISABELL_SUCCESS) return r;
    out->framebuffer=ISABELL_NULL_HANDLE;
fail:
    isabellDestroyMsaaTarget(d,out); return r;
}
