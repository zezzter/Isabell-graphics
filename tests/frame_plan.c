#include "isabell_frame_plan.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed at line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(void) {
    IsabellFrameTiming t={0};
    CHECK(isabellUpdateFrameTiming(&t,10,20,0.5));
    CHECK(isabellUpdateFrameTiming(&t,14,16,0.5) && t.cpuMs==12 && t.gpuMs==18);
    CHECK(!isabellUpdateFrameTiming(&t,NAN,1,0.5));
    IsabellResolutionPolicy p={0.5f,1,0.1f,16,1};
    CHECK(fabsf(isabellAdjustResolution(1,20,p)-0.9f)<1e-5f);
    CHECK(isabellAdjustResolution(0.5f,20,p)==0.5f);
    CHECK(isabellAdjustResolution(0.8f,16,p)==0.8f);
    IsabellMemoryBudget b={100,0,0};
    CHECK(isabellReserveBudget(&b,80) && b.peak==80);
    CHECK(!isabellReserveBudget(&b,21) && b.used==80);
    CHECK(isabellReleaseBudget(&b,50) && b.used==30 && b.peak==80);
    CHECK(!isabellReleaseBudget(&b,31));
    IsabellDrawItem d[]={{1,2,0,5},{0,1,1,2},{1,2,2,3},{1,2,3,5}},scratch[4];
    CHECK(isabellSortDrawItems(d,scratch,4,1));
    CHECK(d[0].drawId==1 && d[1].drawId==0 && d[2].drawId==3 && d[3].drawId==2);
    CHECK(isabellSortDrawItems(d,scratch,4,0) && d[1].drawId==2);
    uint64_t sizes[]={3,5,8},offsets[3],total;
    CHECK(isabellPlanUploadRanges(sizes,3,4,offsets,&total));
    CHECK(offsets[0]==0 && offsets[1]==4 && offsets[2]==12 && total==20);
    sizes[0]=UINT64_MAX; CHECK(!isabellPlanUploadRanges(sizes,3,4,offsets,&total));
    puts("Frame planning helpers passed"); return 0;
}
