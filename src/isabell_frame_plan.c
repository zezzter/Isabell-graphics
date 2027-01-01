#include "isabell_frame_plan.h"
#include <math.h>
#include <stdint.h>
#include <string.h>
int isabellUpdateFrameTiming(IsabellFrameTiming* t,double cpu,double gpu,double a) {
    if (!t || !isfinite(cpu)||!isfinite(gpu)||!isfinite(a)||cpu<0||gpu<0||a<=0||a>1) return 0;
    if (!t->initialized) { t->cpuMs=cpu; t->gpuMs=gpu; t->initialized=1; }
    else { t->cpuMs=(1-a)*t->cpuMs+a*cpu; t->gpuMs=(1-a)*t->gpuMs+a*gpu; }
    return 1;
}
float isabellAdjustResolution(float s,double gpu,IsabellResolutionPolicy p) {
    if (!isfinite(s)||!isfinite(gpu)||gpu<0||!isfinite(p.minScale)||!isfinite(p.maxScale)||
        !isfinite(p.step)||!isfinite(p.targetMs)||!isfinite(p.deadbandMs)||p.minScale<=0||
        p.maxScale>1||p.minScale>p.maxScale||p.step<=0||p.targetMs<=0||p.deadbandMs<0) return s;
    s=fminf(p.maxScale,fmaxf(p.minScale,s));
    if (gpu>p.targetMs+p.deadbandMs) s-=p.step;
    else if (gpu<p.targetMs-p.deadbandMs) s+=p.step;
    return fminf(p.maxScale,fmaxf(p.minScale,s));
}
int isabellReserveBudget(IsabellMemoryBudget* b,uint64_t n) {
    if (!b||b->used>b->limit||n>b->limit-b->used) return 0;
    b->used+=n; if (b->used>b->peak) b->peak=b->used; return 1;
}
int isabellReleaseBudget(IsabellMemoryBudget* b,uint64_t n) {
    if (!b||n>b->used) return 0;
    b->used-=n; return 1;
}
static int before(IsabellDrawItem a,IsabellDrawItem b,int transparent) {
    if (a.pipeline!=b.pipeline) return a.pipeline<b.pipeline;
    if (a.material!=b.material) return a.material<b.material;
    return transparent?a.depth>b.depth:a.depth<b.depth;
}
int isabellSortDrawItems(IsabellDrawItem* items,IsabellDrawItem* scratch,size_t n,int transparent) {
    if (!n) return 1;
    if (!items||!scratch||items==scratch||n>SIZE_MAX/sizeof(*items)) return 0;
    for (size_t i=0;i<n;i++) if (!isfinite(items[i].depth)) return 0;
    IsabellDrawItem* src=items; IsabellDrawItem* dst=scratch;
    for (size_t width=1;width<n;) {
        size_t start=0;
        while (start<n) {
            size_t mid=start+(width<n-start?width:n-start);
            size_t end=mid+(width<n-mid?width:n-mid),i=start,j=mid,k=start;
            while (i<mid && j<end) dst[k++]=before(src[j],src[i],transparent)?src[j++]:src[i++];
            while (i<mid) dst[k++]=src[i++];
            while (j<end) dst[k++]=src[j++];
            start=end;
        }
        IsabellDrawItem* tmp=src; src=dst; dst=tmp;
        if (width>n/2) break;
        width*=2;
    }
    if (src!=items) memcpy(items,src,n*sizeof(*items));
    return 1;
}
int isabellPlanUploadRanges(const uint64_t* sizes,size_t count,uint64_t align,uint64_t* offsets,uint64_t* total) {
    if (!total || !align || (count && (!sizes||!offsets)) || count>SIZE_MAX/sizeof(uint64_t)) return 0;
    *total=0;
    uint64_t at=0;
    for (size_t i=0;i<count;i++) {
        uint64_t pad=(align-at%align)%align;
        if (pad>UINT64_MAX-at || sizes[i]>UINT64_MAX-at-pad) return 0;
        at+=pad; at+=sizes[i];
    }
    at=0;
    for (size_t i=0;i<count;i++) {
        at+=(align-at%align)%align; offsets[i]=at; at+=sizes[i];
    }
    *total=at; return 1;
}
