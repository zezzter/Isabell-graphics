#include "isabell_util.h"
#include "isabell_temporal.h"
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"Failed at line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(void) {
    REQUIRE(isabellMipLevelCount(0,1)==0 && isabellMipLevelCount(1,1)==1);
    REQUIRE(isabellMipLevelCount(1920,1080)==11 && isabellMipLevelCount(UINT32_MAX,1)==32);
    REQUIRE(isabellDispatchGroups(0,64)==0 && isabellDispatchGroups(65,64)==2);
    REQUIRE(isabellDispatchGroups(UINT32_MAX,2)==2147483648u && isabellDispatchGroups(1,0)==0);
    IsabellExtent2D e=isabellRenderExtent((IsabellExtent2D){1920,1080},0.75f,8);
    REQUIRE(e.width==1440 && e.height==808);
    e=isabellRenderExtent((IsabellExtent2D){1,1},0.1f,8);
    REQUIRE(e.width==1 && e.height==1);
    e=isabellRenderExtent((IsabellExtent2D){1920,1080},NAN,8);
    REQUIRE(!e.width && !e.height);
    IsabellRect2D rect;
    REQUIRE(isabellFitRect((IsabellExtent2D){1920,1080},(IsabellExtent2D){4,3},&rect));
    REQUIRE(rect.extent.width==1440 && rect.extent.height==1080 && rect.offset.x==240 && rect.offset.y==0);
    REQUIRE(!isabellFitRect((IsabellExtent2D){0,1},(IsabellExtent2D){1,1},&rect));
    for (int i=0;i<=255;i++) {
        float x=i/255.0f;
        REQUIRE(fabsf(isabellLinearToSrgb(isabellSrgbToLinear(x))-x)<0.00001f);
    }
    REQUIRE(isabellSrgbToLinear(NAN)==0 && isabellLinearToSrgb(-1)==0);
    uint32_t packed=isabellPackRGBA8(1,0.5f,0,1);
    REQUIRE(packed==0xff0080ffu);
    float rgba[4]; isabellUnpackRGBA8(packed,rgba);
    REQUIRE(rgba[0]==1 && rgba[2]==0 && rgba[3]==1 && fabsf(rgba[1]-128.0f/255)<0.00001f);
    float x,y,x2,y2;
    isabellTemporalJitter(0,&x,&y); isabellTemporalJitter(8,&x2,&y2);
    REQUIRE(x==x2 && y==y2 && fabsf(x)<0.5f && fabsf(y)<0.5f);
    isabellTemporalJitter(1,&x2,&y2);
    REQUIRE(x!=x2 || y!=y2);
    IsabellTemporalHistory history={0}; history.valid=1; history.frame=3;
    isabellInvalidateTemporalHistory(&history);
    REQUIRE(!history.valid && !history.frame);
    puts("Utility tests passed"); return 0;
}
