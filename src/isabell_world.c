#include "isabell_world.h"
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

uint32_t isabellTerrainLod(float distance,float base,uint32_t levels) {
    if (!levels || !isfinite(distance) || !isfinite(base) || base<=0 || distance<=base) return 0;
    uint32_t level=0;
    while (level+1<levels && distance>base*2.0f) { base*=2; ++level; }
    return level;
}
int isabellBuildTerrainGrid(uint32_t cells,float size,const float* heights,
    IsabellTerrainVertex* v,size_t vc,uint32_t* ix,size_t ic) {
    if (!cells || cells>65534 || !isfinite(size) || size<=0 || !heights || !v || !ix) return 0;
    uint64_t side=(uint64_t)cells+1, nv=side*side, ni=(uint64_t)cells*cells*6;
    if (nv>UINT32_MAX || nv>vc || ni>ic) return 0;
    for (uint32_t z=0;z<=cells;z++) for (uint32_t x=0;x<=cells;x++) {
        size_t i=(size_t)z*(size_t)side+x;
        v[i]=(IsabellTerrainVertex){size*((float)x/cells),heights[i],size*((float)z/cells)};
    }
    size_t n=0;
    for (uint32_t z=0;z<cells;z++) for (uint32_t x=0;x<cells;x++) {
        uint32_t a=(uint32_t)((uint64_t)z*side+x), b=a+1, c=a+(uint32_t)side, d=c+1;
        ix[n++]=a; ix[n++]=c; ix[n++]=b; ix[n++]=b; ix[n++]=c; ix[n++]=d;
    }
    return 1;
}
typedef struct Cell { int64_t x,y,z; uint32_t vertex; int used; } Cell;
static uint64_t hashcell(int64_t x,int64_t y,int64_t z) {
    uint64_t h=(uint64_t)x*UINT64_C(0x9e3779b185ebca87);
    h^=(uint64_t)y*UINT64_C(0xc2b2ae3d27d4eb4f);
    h^=(uint64_t)z*UINT64_C(0x165667b19e3779f9);
    return h^(h>>32);
}
size_t isabellClusterMeshLod(const IsabellTerrainVertex* v,uint32_t nv,const uint32_t* ix,
    size_t count,float cell,uint32_t* out,size_t cap) {
    if (!v || !nv || !ix || !out || count%3 || cap<count || !isfinite(cell) || cell<=0) return 0;
    if ((uint64_t)nv*2>SIZE_MAX/sizeof(Cell) || (uint64_t)nv>SIZE_MAX/sizeof(uint32_t)) return 0;
    size_t slots=1;
    while (slots<(size_t)nv*2) { if (slots>SIZE_MAX/2) return 0; slots*=2; }
    Cell* table=calloc(slots,sizeof(*table));
    uint32_t* remap=malloc((size_t)nv*sizeof(*remap));
    if (!table || !remap) { free(table); free(remap); return 0; }
    size_t n=0;
    for (uint32_t i=0;i<nv;i++) {
        double x=floor((double)v[i].x/cell),y=floor((double)v[i].y/cell),z=floor((double)v[i].z/cell);
        /* Leave a margin around the signed integer limits for conversion. */
        if (!isfinite(x)||!isfinite(y)||!isfinite(z)||fabs(x)>9e18||fabs(y)>9e18||fabs(z)>9e18) goto fail;
        int64_t a=(int64_t)x,b=(int64_t)y,c=(int64_t)z;
        size_t s=(size_t)hashcell(a,b,c)&(slots-1);
        while (table[s].used && (table[s].x!=a || table[s].y!=b || table[s].z!=c)) s=(s+1)&(slots-1);
        if (!table[s].used) table[s]=(Cell){a,b,c,i,1};
        remap[i]=table[s].vertex;
    }
    for (size_t i=0;i<count;i++) if (ix[i]>=nv) goto fail;
    for (size_t i=0;i<count;i+=3) {
        uint32_t a=remap[ix[i]],b=remap[ix[i+1]],c=remap[ix[i+2]];
        if (a==b || b==c || a==c) continue;
        out[n++]=a; out[n++]=b; out[n++]=c;
    }
    free(table); free(remap); return n;
fail:
    free(table); free(remap); return 0;
}
void isabellBlendJointPoses(const IsabellJointPose* a,const IsabellJointPose* b,
    float t,IsabellJointPose* out,size_t count) {
    if (!a || !b || !out || !isfinite(t)) return;
    t=fminf(1,fmaxf(0,t));
    for (size_t i=0;i<count;i++) {
        IsabellJointPose p;
        float dot=0, norm=0;
        for (int k=0;k<4;k++) dot+=a[i].rotation[k]*b[i].rotation[k];
        for (int k=0;k<3;k++) {
            p.translation[k]=a[i].translation[k]+t*(b[i].translation[k]-a[i].translation[k]);
            p.scale[k]=a[i].scale[k]+t*(b[i].scale[k]-a[i].scale[k]);
        }
        for (int k=0;k<4;k++) {
            p.rotation[k]=(1-t)*a[i].rotation[k]+t*(dot<0?-1.0f:1.0f)*b[i].rotation[k];
            norm+=p.rotation[k]*p.rotation[k];
        }
        if (norm>1e-12f) for (int k=0;k<4;k++) p.rotation[k]/=sqrtf(norm);
        else { memset(p.rotation,0,sizeof(p.rotation)); p.rotation[3]=1; }
        out[i]=p;
    }
}
IsabellMat4 isabellJointPoseMatrix(const IsabellJointPose* p) {
    if (!p) return isabellMatIdentity();
    float x=p->rotation[0],y=p->rotation[1],z=p->rotation[2],w=p->rotation[3];
    float n=sqrtf(x*x+y*y+z*z+w*w);
    if (n>1e-6f) { x/=n; y/=n; z/=n; w/=n; } else { x=y=z=0; w=1; }
    IsabellMat4 m={{(1-2*(y*y+z*z)),2*(x*y+z*w),2*(x*z-y*w),0,
        2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0,
        2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0,
        p->translation[0],p->translation[1],p->translation[2],1}};
    for (int c=0;c<3;c++) for (int r=0;r<3;r++) m.m[c*4+r]*=p->scale[c];
    return m;
}
int isabellBuildJointMatrices(const IsabellJointPose* poses,const int32_t* parents,size_t count,IsabellMat4* world) {
    if ((!poses || !parents || !world) && count) return 0;
    for (size_t i=0;i<count;i++) if (parents[i]<-1 || (parents[i]>=0 && (size_t)parents[i]>=i)) return 0;
    for (size_t i=0;i<count;i++) {
        IsabellMat4 local=isabellJointPoseMatrix(&poses[i]);
        world[i]=parents[i]<0?local:isabellMatMultiply(world[parents[i]],local);
    }
    return 1;
}
int isabellProjectDecal(const IsabellMat4* m,IsabellVec3 p,float uv[2]) {
    if (!m || !uv) return 0;
    float v[4];
    for (int r=0;r<4;r++) v[r]=m->m[r]*p.x+m->m[4+r]*p.y+m->m[8+r]*p.z+m->m[12+r];
    if (!isfinite(v[3]) || fabsf(v[3])<1e-8f) return 0;
    for (int i=0;i<3;i++) { v[i]/=v[3]; if (!isfinite(v[i]) || fabsf(v[i])>0.5f) return 0; }
    uv[0]=v[0]+0.5f; uv[1]=v[2]+0.5f; return 1;
}
