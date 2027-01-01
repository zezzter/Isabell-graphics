#include "isabell_screen_effects.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed at line %d\n",__LINE__); return 1; } } while (0)
int main(void) {
    IsabellBloomLevel l[8];
    CHECK(isabellPlanBloom(0,10,l,8)==0);
    CHECK(isabellPlanBloom(1,1,l,8)==0);
    CHECK(isabellPlanBloom(5,3,l,8)==3);
    CHECK(l[0].width==3 && l[0].height==2);
    CHECK(l[1].width==2 && l[1].height==1);
    CHECK(l[2].width==1 && l[2].height==1);
    CHECK(isabellPlanBloom(1920,1080,l,2)==2);
    CHECK(isabellPlanBloom(UINT32_MAX,1,l,1)==1 && l[0].width==2147483648u);
    CHECK(isabellCreateBloomPairDescriptors(NULL,NULL,NULL,NULL,NULL)!=ISABELL_SUCCESS);
    puts("Screen effect helpers passed"); return 0;
}
