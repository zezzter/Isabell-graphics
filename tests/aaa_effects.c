#include "isabell/isabell_aaa_effects.h"
#undef NDEBUG
#include <assert.h>
#include <math.h>
int main(void) {
    IsabellHiZLevel levels[16];
    assert(isabellPlanHiZ(5,3,levels,16)==3);
    assert(levels[0].width==5 && levels[0].height==3);
    assert(levels[1].width==2 && levels[1].height==1);
    assert(levels[2].width==1 && levels[2].height==1);
    assert(isabellPlanHiZ(0,5,levels,16)==0 && isabellPlanHiZ(8,8,levels,2)==2);
    uint32_t bins[256]={0}; float out=0;
    IsabellExposureParams p={-8,8,0.18f,0.01f,16,2,4,0.5f};
    assert(isabellAdaptExposure(bins,&p,1,&out) && out==1);
    bins[128]=100;
    assert(isabellAdaptExposure(bins,&p,1,&out) && out<1 && out>0.18f);
    p.dt=0; assert(isabellAdaptExposure(bins,&p,1,&out) && out==1);
    p.maxLog=p.minLog; assert(!isabellAdaptExposure(bins,&p,1,&out));
    return 0;
}
