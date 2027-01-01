#include "isabell_world_stream.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed at line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(void) {
    IsabellTerrainVertex v[8]={{0,0,0},{1,1,0},{0,2,1},{1,3,1}};
    uint32_t ix[24];
    CHECK(isabellBuildTerrainSkirt(1,2,v,7,ix,24)==0);
    CHECK(isabellBuildTerrainSkirt(1,2,v,8,ix,24)==24);
    CHECK(v[4].y==-2 && v[5].y==-1 && v[6].y==1 && v[7].y==0);
    CHECK(ix[0]==0 && ix[1]==1 && ix[2]==4 && ix[19]==0);
    CHECK(isabellBuildTerrainSkirt(UINT32_MAX,1,v,8,ix,24)==0);
    float thresholds[]={10,20};
    CHECK(isabellSelectMeshLod(10.5f,thresholds,3,0,0.1f)==0);
    CHECK(isabellSelectMeshLod(12,thresholds,3,0,0.1f)==1);
    CHECK(isabellSelectMeshLod(9.5f,thresholds,3,1,0.1f)==1);
    CHECK(isabellSelectMeshLod(8,thresholds,3,1,0.1f)==0);
    CHECK(isabellSelectMeshLod(100,thresholds,3,0,0.1f)==2);
    float times[]={2,4,6};
    IsabellJointPose p[3]={0},out;
    for (int i=0;i<3;i++) { p[i].rotation[3]=1; p[i].scale[0]=p[i].scale[1]=p[i].scale[2]=1; p[i].translation[0]=i*2; }
    CHECK(isabellSampleJointAnimation(times,p,3,1,3,0,&out,1) && out.translation[0]==1);
    CHECK(isabellSampleJointAnimation(times,p,3,1,1,1,&out,1) && out.translation[0]==3);
    CHECK(isabellSampleJointAnimation(times,p,3,1,6,1,&out,1) && out.translation[0]==0);
    CHECK(isabellSampleJointAnimation(times,p,3,1,100,0,&out,1) && out.translation[0]==4);
    times[1]=2; CHECK(!isabellSampleJointAnimation(times,p,3,1,3,0,&out,1));
    IsabellMat4 m=isabellMatIdentity();
    CHECK(isabellDecalOpacity(&m,(IsabellVec3){0,0,0},0.5f)==1);
    CHECK(fabsf(isabellDecalOpacity(&m,(IsabellVec3){0.375f,0,0},0.5f)-0.5f)<1e-5f);
    CHECK(isabellDecalOpacity(&m,(IsabellVec3){1,0,0},0.5f)==0);
    IsabellVirtualPage pages[]={{2,1,0},{1,0,1},{2,1,0},{1,0,0}};
    CHECK(isabellUniqueVirtualFeedback(pages,4,pages,4)==3);
    CHECK(pages[0].x==1 && pages[0].mip==0 && pages[2].mip==1);
    CHECK(isabellUniqueVirtualFeedback(pages,4,pages,3)==SIZE_MAX);
    puts("World stream helpers passed"); return 0;
}
