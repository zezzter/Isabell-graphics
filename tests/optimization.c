#include "isabell_scene.h"
#include "isabell_streaming.h"
#include "isabell_virtual_texture.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(void) {
    IsabellMat4 m=isabellMatPerspective(0.9f,1.5f,0.1f,100),inv;
    CHECK(isabellMatInverse(&m,&inv));
    IsabellMat4 identity=isabellMatMultiply(m,inv);
    for (int i=0;i<16;i++) CHECK(fabsf(identity.m[i]-(i%5==0?1.0f:0.0f))<0.0001f);
    IsabellMat4 zero={{0}}; CHECK(!isabellMatInverse(&zero,&inv));
    CHECK(isabellPlanStreamMip(1024,1024,11,0,1048576)==1);
    CHECK(isabellPlanStreamMip(1024,1024,11,2,1048576)==2);
    CHECK(isabellPlanStreamMip(1,1,1,0,3)==1);
    IsabellPageSlot slots[3]={{{1,2,0},1,1},{{3,4,1},2,1},{{5,6,2},3,1}};
    uint32_t table[8],slot;
    CHECK(isabellBuildVirtualPageIndex(slots,3,table,8));
    for (uint32_t i=0;i<3;i++) CHECK(isabellFindVirtualPage(slots,3,table,8,slots[i].page,&slot) && slot==i);
    CHECK(!isabellFindVirtualPage(slots,3,table,8,(IsabellVirtualPage){0,0,0},&slot));
    CHECK(!isabellBuildVirtualPageIndex(slots,3,table,4));
    puts("Optimization helpers passed"); return 0;
}
