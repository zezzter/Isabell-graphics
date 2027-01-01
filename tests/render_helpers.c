#include "isabell_render.h"
#include "isabell_graph.h"
#include <math.h>
#include <stdio.h>
static IsabellResult record(IsabellCommandBuffer c,void* data) {
    (void)c; (void)data; return ISABELL_SUCCESS;
}
int main(void) {
    IsabellGraphPass passes[3]={{2,record,NULL},{0,record,NULL},{1,record,NULL}};
    IsabellRenderGraph graph;
    if (isabellCompileRenderGraph(passes,3,&graph)!=ISABELL_SUCCESS ||
        graph.order[0]!=1 || graph.order[1]!=0 || graph.order[2]!=2) return 1;
    passes[1].dependsOn=4;
    if (isabellCompileRenderGraph(passes,3,&graph)==ISABELL_SUCCESS) return 2;
    IsabellMat4 m=isabellCamera2DMatrix((IsabellCamera2D){100,50,2,0},800,600);
    float x=m.m[0]*100+m.m[12], y=m.m[5]*50+m.m[13];
    if (fabsf(x)>0.0001f || fabsf(y)>0.0001f || fabsf(m.m[0]-0.005f)>0.0001f) return 3;
    puts("Render graph and camera helpers passed");
    return 0;
}
