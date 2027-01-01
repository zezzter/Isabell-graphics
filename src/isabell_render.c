#include "isabell_render.h"
#include <string.h>
#include <math.h>

void isabellDestroyRenderTarget(const IsabellGraphicsDevice* d, IsabellRenderTarget* t) {
    if (!t) return;
    isabellDestroyColorFramebuffer(d,t->framebuffer);
    isabellDestroyImageResource(d,&t->depth);
    isabellDestroyImageResource(d,&t->color);
    memset(t,0,sizeof(*t));
}
IsabellResult isabellCreateRenderTarget(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* p, uint32_t w, uint32_t h, IsabellFormat color, IsabellFormat depth,
    IsabellRenderTarget* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || (!!p->hasDepth != (depth != ISABELL_FORMAT_UNDEFINED))) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellResult r=isabellCreateRenderImage(physical,d,w,h,color,&out->color);
    if (r!=ISABELL_SUCCESS) goto fail;
    if (p->hasDepth) {
        r=isabellCreateDepthImage(physical,d,w,h,depth,&out->depth);
        if (r!=ISABELL_SUCCESS) goto fail;
        r=isabellCreateDepthFramebuffer(d,p,out->color.view,out->depth.view,w,h,&out->framebuffer);
    } else r=isabellCreateColorFramebuffer(d,p,out->color.view,w,h,&out->framebuffer);
    if (r!=ISABELL_SUCCESS) goto fail;
    out->width=w; out->height=h; return r;
fail:
    isabellDestroyRenderTarget(d,out); return r;
}
IsabellMat4 isabellMatOrthographic(float l,float r,float t,float b,float n,float f) {
    IsabellMat4 m={{0}};
    if (r==l || b==t || f==n) return m;
    m.m[0]=2/(r-l); m.m[5]=2/(b-t); m.m[10]=1/(f-n);
    m.m[12]=-(r+l)/(r-l); m.m[13]=-(b+t)/(b-t); m.m[14]=-n/(f-n); m.m[15]=1;
    return m;
}
int isabellCmdClipRect(IsabellCommandBuffer cmd,int32_t x,int32_t y,uint32_t w,uint32_t h,uint32_t fw,uint32_t fh) {
    if (!cmd || fw>INT32_MAX || fh>INT32_MAX) return 0;
    int64_t l=x,t=y,r=(int64_t)x+w,b=(int64_t)y+h;
    if (l<0) l=0; if (t<0) t=0;
    if (r>fw) r=fw; if (b>fh) b=fh;
    if (r<=l || b<=t) return 0;
    IsabellRect2D rect={{(int32_t)l,(int32_t)t},{(uint32_t)(r-l),(uint32_t)(b-t)}};
    isabellCmdSetScissor(cmd,0,1,&rect); return 1;
}
void isabellCmdDrawMeshInstances(IsabellCommandBuffer cmd,uint32_t count,uint32_t instances,
    uint32_t first,int32_t offset,uint32_t firstInstance) {
    if (cmd && count && instances) isabellCmdDrawIndexed(cmd,count,instances,first,offset,firstInstance);
}
void isabellCmdBindMaterial(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,
    const IsabellMaterial* m,uint32_t setIndex,uint32_t offset) {
    if (!cmd || !p || !p->layout || !m) return;
    if (m->set) isabellCmdBindGraphicsDescriptors(cmd,p,setIndex,1,&m->set);
    isabellCmdPushConstants(cmd,p->layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,offset,sizeof(m->tint),m->tint);
}

IsabellResult isabellCreateShadowTarget(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* d,
    const IsabellGraphicsPipeline* p,uint32_t size,IsabellRenderTarget* out) {
    return isabellCreateRenderTarget(physical,d,p,size,size,ISABELL_FORMAT_R32_SFLOAT,ISABELL_FORMAT_D32_SFLOAT,out);
}
void isabellCmdBeginShadowPass(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* p,const IsabellRenderTarget* t) {
    if (!t) return;
    const float farDepth[4]={1,1,1,1};
    isabellCmdBeginColorPass(cmd,p,t->framebuffer,t->width,t->height,farDepth);
}
IsabellMat4 isabellCamera2DMatrix(IsabellCamera2D camera,float width,float height) {
    IsabellMat4 zero={{0}};
    if (!(width>0 && height>0 && camera.zoom>0)) return zero;
    float c=cosf(camera.rotation),s=sinf(camera.rotation);
    IsabellMat4 view=isabellMatIdentity();
    view.m[0]=c; view.m[1]=-s; view.m[4]=s; view.m[5]=c;
    view.m[12]=-c*camera.centerX-s*camera.centerY;
    view.m[13]=s*camera.centerX-c*camera.centerY;
    IsabellMat4 projection=isabellMatOrthographic(-width/(2*camera.zoom),width/(2*camera.zoom),
        -height/(2*camera.zoom),height/(2*camera.zoom),0,1);
    return isabellMatMultiply(projection,view);
}
