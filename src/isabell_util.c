#include "isabell_util.h"
#include <math.h>
#include <limits.h>
uint32_t isabellMipLevelCount(uint32_t w,uint32_t h) {
    if (!w || !h) return 0;
    uint32_t n=1,dim=w>h?w:h;
    while (dim>1) { dim>>=1; n++; }
    return n;
}
uint32_t isabellDispatchGroups(uint32_t items,uint32_t group) {
    return group?items/group+(items%group!=0):0;
}
static uint32_t scaled_axis(uint32_t size,float scale,uint32_t alignment) {
    uint32_t n=(uint32_t)((double)size*scale);
    if (!n) return 1;
    if (n>=alignment) n-=n%alignment;
    return n?n:1;
}
IsabellExtent2D isabellRenderExtent(IsabellExtent2D display,float scale,uint32_t alignment) {
    if (!display.width || !display.height || !alignment || !isfinite(scale) || scale<=0 || scale>1)
        return (IsabellExtent2D){0,0};
    return (IsabellExtent2D){scaled_axis(display.width,scale,alignment),scaled_axis(display.height,scale,alignment)};
}
int isabellFitRect(IsabellExtent2D fb,IsabellExtent2D content,IsabellRect2D* out) {
    if (!out) return 0;
    *out=(IsabellRect2D){{0,0},{0,0}};
    if (!fb.width || !fb.height || !content.width || !content.height ||
        fb.width>INT32_MAX || fb.height>INT32_MAX) return 0;
    uint32_t w=fb.width,h=fb.height;
    if ((uint64_t)w*content.height>(uint64_t)h*content.width) {
        w=(uint32_t)((uint64_t)h*content.width/content.height);
        if (!w) w=1;
    } else {
        h=(uint32_t)((uint64_t)w*content.height/content.width);
        if (!h) h=1;
    }
    *out=(IsabellRect2D){{(int32_t)((fb.width-w)/2),(int32_t)((fb.height-h)/2)},{w,h}};
    return 1;
}
static float unit(float x) { return !(x>0)?0:x>=1?1:x; }
float isabellSrgbToLinear(float value) {
    float x=unit(value);
    return x<=0.04045f?x/12.92f:powf((x+0.055f)/1.055f,2.4f);
}
float isabellLinearToSrgb(float value) {
    float x=unit(value);
    return x<=0.0031308f?x*12.92f:1.055f*powf(x,1.0f/2.4f)-0.055f;
}
static uint32_t byte(float x) { return (uint32_t)(unit(x)*255.0f+0.5f); }
uint32_t isabellPackRGBA8(float r,float g,float b,float a) {
    return byte(r)|(byte(g)<<8)|(byte(b)<<16)|(byte(a)<<24);
}
void isabellUnpackRGBA8(uint32_t p,float rgba[4]) {
    if (!rgba) return;
    for (unsigned i=0;i<4;i++) rgba[i]=(float)((p>>(8*i))&255u)/255.0f;
}
