#include "isabell_clustered.h"
#include <stdio.h>
#include <math.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(void) {
    IsabellClusterGrid g={2,2,4,0.1f,10,1,1};
    IsabellClusterLight lights[]={{{0,0,-2,1},{1,1,1,1}},{{100,0,-2,1},{1,1,1,1}}};
    IsabellClusterRange ranges[16]; uint32_t indices[16]; size_t count=0;
    CHECK(isabellClusterCount(g)==16);
    CHECK(isabellBuildLightClusters(g,lights,2,ranges,16,NULL,0,&count) && count>0 && count<=16);
    CHECK(!isabellBuildLightClusters(g,lights,2,ranges,16,indices,0,&count));
    CHECK(isabellBuildLightClusters(g,lights,2,ranges,16,indices,16,&count));
    for(size_t i=0;i<count;i++) CHECK(indices[i]==0);
    CHECK(isabellBuildLightClusters(g,NULL,0,ranges,16,NULL,0,&count) && count==0);
    g.nearPlane=0; CHECK(!isabellClusterCount(g));
    g.nearPlane=0.1f; g.x=UINT32_MAX; CHECK(!isabellClusterCount(g));
    puts("Cluster tests passed"); return 0;
}
