#include "isabell_aaa_effects.h"
#include <math.h>
_Static_assert(sizeof(IsabellHiZCullParams)==16,"Hi-Z push layout");
_Static_assert(sizeof(IsabellExposureParams)==32,"exposure push layout");
_Static_assert(sizeof(IsabellContactShadowParams)==32,"contact shadow push layout");
size_t isabellPlanHiZ(uint32_t w,uint32_t h,IsabellHiZLevel* levels,size_t cap) {
    if (!w || !h || !levels) return 0;
    size_t n=0;
    while (n<cap) {
        levels[n++]=(IsabellHiZLevel){w,h};
        if (w==1 && h==1) break;
        w=w>1?w/2:1; h=h>1?h/2:1;
    }
    return n;
}
int isabellAdaptExposure(const uint32_t bins[256],const IsabellExposureParams* p,float old,float* out) {
    if (!bins || !p || !out || !isfinite(old) || !isfinite(p->minLog) || !isfinite(p->maxLog) ||
        !isfinite(p->key) || !isfinite(p->minExposure) || !isfinite(p->maxExposure) ||
        !isfinite(p->brightenRate) || !isfinite(p->darkenRate) || !isfinite(p->dt) ||
        p->maxLog<=p->minLog || p->key<=0 || p->minExposure<=0 || p->maxExposure<p->minExposure ||
        p->brightenRate<0 || p->darkenRate<0 || p->dt<0 || old<=0) return 0;
    uint64_t count=0; double sum=0;
    for (unsigned i=1;i<256;i++) {
        count+=bins[i];
        sum+=(double)bins[i]*(p->minLog+(i-1)*(double)(p->maxLog-p->minLog)/254.0);
    }
    if (!count) { *out=old; return 1; }
    float target=(float)fmin(p->maxExposure,fmax(p->minExposure,p->key/exp2(sum/(double)count)));
    old=fminf(p->maxExposure,fmaxf(p->minExposure,old));
    float rate=target>old?p->brightenRate:p->darkenRate;
    *out=old+(target-old)*(-expm1f(-rate*p->dt));
    return 1;
}
