#ifndef ISABELL_SPRITE_H_
#define ISABELL_SPRITE_H_
#include "isabell_batch.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellUvRect { float u0,v0,u1,v1; } IsabellUvRect;
/* Regular atlas grid. Inset by half a texel to reduce linear filtering bleed. */
int isabellAtlasFrame(uint32_t textureWidth,uint32_t textureHeight,uint32_t columns,uint32_t rows,
    uint32_t frame,int inset,IsabellUvRect* out);
/* Time in seconds. Returns zero on invalid input. */
uint32_t isabellAnimationFrame(double seconds,double fps,uint32_t frameCount,int loop);
/* Rectangle in clip coordinates, in perimeter order. */
int isabellAddSpriteRect(IsabellQuadBatch* batch,float x,float y,float width,float height,float depth,
    IsabellUvRect uv,const float color[4]);
#ifdef __cplusplus
}
#endif
#endif
