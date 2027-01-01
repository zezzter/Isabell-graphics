#include "isabell_sprite.h"
#include <math.h>
#include <string.h>
int isabellAtlasFrame(uint32_t w,uint32_t h,uint32_t cols,uint32_t rows,uint32_t frame,int inset,IsabellUvRect* out) {
    if (!out || !w || !h || !cols || !rows || w%cols || h%rows || (uint64_t)frame>=(uint64_t)cols*rows) return 0;
    float cw=(float)(w/cols),ch=(float)(h/rows),pad=inset?0.5f:0;
    float x=(frame%cols)*cw,y=(frame/cols)*ch;
    *out=(IsabellUvRect){(x+pad)/w,(y+pad)/h,(x+cw-pad)/w,(y+ch-pad)/h};
    return 1;
}
uint32_t isabellAnimationFrame(double seconds,double fps,uint32_t count,int loop) {
    if (!count || !(seconds>=0) || !(fps>0) || !isfinite(seconds) || !isfinite(fps)) return 0;
    double frame=seconds*fps;
    if (!isfinite(frame)) return 0;
    if (loop) return (uint32_t)fmod(floor(frame),(double)count);
    return frame>=count?count-1:(uint32_t)frame;
}
int isabellAddSpriteRect(IsabellQuadBatch* b,float x,float y,float w,float h,float z,IsabellUvRect uv,const float color[4]) {
    if (!b || !color || !(w>0) || !(h>0)) return 0;
    IsabellBatchVertex v[4]={
        {{x,y,z},{uv.u0,uv.v0},{0}},{{x+w,y,z},{uv.u1,uv.v0},{0}},
        {{x+w,y+h,z},{uv.u1,uv.v1},{0}},{{x,y+h,z},{uv.u0,uv.v1},{0}}};
    for (int i=0;i<4;i++) memcpy(v[i].color,color,4*sizeof(float));
    return isabellAddQuad(b,v);
}
