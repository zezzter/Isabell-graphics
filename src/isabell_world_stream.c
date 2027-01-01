#include "isabell_world_stream.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

size_t isabellBuildTerrainSkirt(uint32_t c,float depth,IsabellTerrainVertex* v,
    size_t vc,uint32_t* ix,size_t ic) {
    if (!c || c>65533 || !isfinite(depth) || depth<=0 || !v || !ix) return 0;
    uint64_t side=(uint64_t)c+1, base=side*side, edge=(uint64_t)c*4;
    if (base+edge>UINT32_MAX || base+edge>vc || edge*6>ic) return 0;
    for (uint32_t i=0;i<(uint32_t)base;i++)
        if (!isfinite(v[i].x)||!isfinite(v[i].y)||!isfinite(v[i].z)||!isfinite(v[i].y-depth)) return 0;
    /* Walk the perimeter clockwise in XZ, without repeating corners. */
    for (uint32_t k=0;k<(uint32_t)edge;k++) {
        uint32_t x,z;
        if (k<c) { x=k; z=0; }
        else if (k<2*c) { x=c; z=k-c; }
        else if (k<3*c) { x=3*c-k; z=c; }
        else { x=0; z=4*c-k; }
        uint32_t a=(uint32_t)((uint64_t)z*side+x);
        v[(size_t)base+k]=v[a]; v[(size_t)base+k].y-=depth;
        uint32_t kn=(k+1)%(uint32_t)edge;
        uint32_t xn,zn;
        if (kn<c) { xn=kn; zn=0; }
        else if (kn<2*c) { xn=c; zn=kn-c; }
        else if (kn<3*c) { xn=3*c-kn; zn=c; }
        else { xn=0; zn=4*c-kn; }
        uint32_t b=(uint32_t)((uint64_t)zn*side+xn);
        uint32_t lo=(uint32_t)base+k, ln=(uint32_t)base+kn;
        size_t j=(size_t)k*6;
        ix[j]=a; ix[j+1]=b; ix[j+2]=lo;
        ix[j+3]=b; ix[j+4]=ln; ix[j+5]=lo;
    }
    return (size_t)edge*6;
}
uint32_t isabellSelectMeshLod(float d,const float* t,uint32_t levels,uint32_t current,float h) {
    if (!levels) return 0;
    if (current>=levels) current=levels-1;
    if (!isfinite(d)||d<0||!isfinite(h)||h<0||h>=1||(!t && levels>1)) return current;
    for (uint32_t i=0;i+1<levels;i++)
        if (!isfinite(t[i]) || t[i]<=0 || (i && t[i]<=t[i-1])) return current;
    while (current+1<levels && d>t[current]*(1+h)) ++current;
    while (current && d<t[current-1]*(1-h)) --current;
    return current;
}
int isabellSampleJointAnimation(const float* times,const IsabellJointPose* poses,
    size_t keys,size_t joints,float time,int loop,IsabellJointPose* out,size_t cap) {
    if (!times||!poses||!out||!keys||!joints||cap<joints||keys>SIZE_MAX/joints ||
        keys*joints>SIZE_MAX/sizeof(*poses)||!isfinite(time)) return 0;
    for (size_t i=0;i<keys;i++)
        if (!isfinite(times[i]) || (i && times[i]<=times[i-1])) return 0;
    double t=time, first=times[0], last=times[keys-1];
    if (loop && last>first) {
        double duration=last-first;
        t=fmod(t-first,duration);
        if (t<0) t+=duration;
        t+=first;
    }
    if (t<=first || keys==1) { memmove(out,poses,joints*sizeof(*out)); return 1; }
    if (t>=last) { memmove(out,poses+(keys-1)*joints,joints*sizeof(*out)); return 1; }
    size_t lo=0,hi=keys-1;
    while (hi-lo>1) { size_t mid=lo+(hi-lo)/2; if (times[mid]<=t) lo=mid; else hi=mid; }
    float blend=(float)((t-times[lo])/((double)times[hi]-times[lo]));
    isabellBlendJointPoses(poses+lo*joints,poses+hi*joints,blend,out,joints);
    return 1;
}
float isabellDecalOpacity(const IsabellMat4* m,IsabellVec3 p,float fade) {
    float uv[2];
    if (!isfinite(fade)||fade<0||fade>1||!isabellProjectDecal(m,p,uv)) return 0;
    if (!fade) return 1;
    float v[4];
    for (int r=0;r<4;r++) v[r]=m->m[r]*p.x+m->m[4+r]*p.y+m->m[8+r]*p.z+m->m[12+r];
    float edge=fmaxf(fabsf(v[0]/v[3]),fmaxf(fabsf(v[1]/v[3]),fabsf(v[2]/v[3])));
    float t=fminf(1,fmaxf(0,(0.5f-edge)/(0.5f*fade)));
    return t*t*(3-2*t);
}
static int page_cmp(const void* aa,const void* bb) {
    const IsabellVirtualPage* a=aa; const IsabellVirtualPage* b=bb;
    if (a->mip!=b->mip) return a->mip<b->mip?-1:1;
    if (a->y!=b->y) return a->y<b->y?-1:1;
    if (a->x!=b->x) return a->x<b->x?-1:1;
    return 0;
}
size_t isabellUniqueVirtualFeedback(const IsabellVirtualPage* in,size_t count,
    IsabellVirtualPage* out,size_t cap) {
    if (!count) return 0;
    if (!in||!out||cap<count||count>SIZE_MAX/sizeof(*out)) return SIZE_MAX;
    memmove(out,in,count*sizeof(*out)); qsort(out,count,sizeof(*out),page_cmp);
    size_t n=1;
    for (size_t i=1;i<count;i++) if (page_cmp(&out[n-1],&out[i])) out[n++]=out[i];
    return n;
}
