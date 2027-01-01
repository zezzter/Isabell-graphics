#include "isabell_visibility.h"
#include <math.h>
#include <string.h>
int isabellExtractFrustum(const IsabellMat4* m,IsabellFrustum* out) {
    if (!m || !out) return 0;
    IsabellFrustum f;
    for (int i=0;i<6;i++) {
        float p[4];
        for (int c=0;c<4;c++) {
            float w=m->m[c*4+3];
            if (i==4) p[c]=m->m[c*4+2];
            else if (i==5) p[c]=w-m->m[c*4+2];
            else p[c]=w+((i%2)==0?1.0f:-1.0f)*m->m[c*4+i/2];
        }
        float n=sqrtf(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]);
        if (!(n>0) || !isfinite(n)) return 0;
        f.planes[i]=(IsabellPlane){p[0]/n,p[1]/n,p[2]/n,p[3]/n};
    }
    *out=f; return 1;
}
int isabellFrustumIntersectsAabb(const IsabellFrustum* f,const IsabellAabb* b) {
    if (!f || !b || b->min.x>b->max.x || b->min.y>b->max.y || b->min.z>b->max.z) return 0;
    for (int i=0;i<6;i++) {
        IsabellPlane p=f->planes[i];
        float x=p.x>=0?b->max.x:b->min.x, y=p.y>=0?b->max.y:b->min.y, z=p.z>=0?b->max.z:b->min.z;
        if (p.x*x+p.y*y+p.z*z+p.d<0) return 0;
    }
    return 1;
}
int isabellFrustumIntersectsSphere(const IsabellFrustum* f,IsabellVec3 c,float r) {
    if (!f || !(r>=0)) return 0;
    for (int i=0;i<6;i++) {
        IsabellPlane p=f->planes[i];
        if (p.x*c.x+p.y*c.y+p.z*c.z+p.d < -r) return 0;
    }
    return 1;
}
int isabellPrepareLodTable(const float* thresholds,uint32_t count,float h,IsabellLodTable* out) {
    if (!out) return 0;
    *out=(IsabellLodTable){0};
    if (!count || !thresholds || !isfinite(h) || h<0 || h>0.49f) return 0;
    for (uint32_t i=0;i<count-1;i++)
        if (!(thresholds[i]>0) || (i && thresholds[i]<=thresholds[i-1])) return 0;
    *out=(IsabellLodTable){thresholds,count,h}; return 1;
}
uint32_t isabellSelectPreparedLod(const IsabellLodTable* table,float distance,uint32_t prev) {
    if (!table || !table->thresholds || !table->levelCount || !isfinite(distance)) return 0;
    uint32_t count=table->levelCount, lod=prev<count?prev:0;
    const float* thresholds=table->thresholds;
    float h=table->hysteresis;
    while (lod+1<count && distance>thresholds[lod]*(1+h)) ++lod;
    while (lod>0 && distance<thresholds[lod-1]*(1-h)) --lod;
    return lod;
}
uint32_t isabellSelectLod(float distance,const float* thresholds,uint32_t count,uint32_t prev,float h) {
    IsabellLodTable table;
    if (!isabellPrepareLodTable(thresholds,count,h,&table)) return 0;
    return isabellSelectPreparedLod(&table,distance,prev);
}
void isabellCmdDrawIndexedIndirectOne(IsabellCommandBuffer cmd,IsabellBuffer buffer,IsabellDeviceSize offset) {
    if (cmd && buffer && offset%4==0)
        isabellCmdDrawIndexedIndirect(cmd,buffer,offset,1,sizeof(IsabellDrawIndexedIndirectCommand));
}
