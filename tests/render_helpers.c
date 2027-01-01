#include "isabell_render.h"
#include "isabell_graph.h"
#include "isabell_image_graph.h"
#include "isabell_visibility.h"
#include "isabell_sprite.h"
#include "isabell_cascades.h"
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
    IsabellMat4 identity=isabellMatIdentity();
    IsabellFrustum frustum;
    if (!isabellExtractFrustum(&identity,&frustum) ||
        !isabellFrustumIntersectsSphere(&frustum,(IsabellVec3){0,0,0.5f},0.1f) ||
        isabellFrustumIntersectsSphere(&frustum,(IsabellVec3){3,0,0.5f},0.1f)) return 4;
    IsabellAabb box={{-0.5f,-0.5f,0.1f},{0.5f,0.5f,0.9f}};
    if (!isabellFrustumIntersectsAabb(&frustum,&box)) return 5;
    float lods[2]={10,20};
    if (isabellSelectLod(11,lods,3,0,0.05f)!=1 || isabellSelectLod(9.8f,lods,3,1,0.05f)!=1) return 6;
    IsabellLodTable table;
    if (!isabellPrepareLodTable(lods,3,0.05f,&table)) return 14;
    for (int i=0;i<1000;i++) for (uint32_t prev=0;prev<5;prev++) {
        float distance=(float)i*0.05f;
        if (isabellSelectLod(distance,lods,3,prev,0.05f)!=isabellSelectPreparedLod(&table,distance,prev)) return 15;
    }
    float badLods[]={20,10};
    if (isabellPrepareLodTable(badLods,3,0.1f,&table)) return 16;
    IsabellUvRect uv;
    if (!isabellAtlasFrame(64,64,4,4,5,1,&uv) || fabsf(uv.u0-16.5f/64)>0.0001f ||
        isabellAnimationFrame(1.25,4,4,1)!=1 || isabellAnimationFrame(10,4,4,0)!=3) return 7;
    IsabellGraphImageUse use={0,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_SAMPLED};
    IsabellImagePass ip={ {0,record,NULL},1,&use };
    IsabellImageGraph ig;
    if (isabellCompileImageGraph(&ip,1,1,&ig)!=ISABELL_SUCCESS) return 8;
    use.imageIndex=1;
    if (isabellCompileImageGraph(&ip,1,1,&ig)==ISABELL_SUCCESS) return 9;
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,2,8},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,1.5f,0.1f,40);
    IsabellMat4 vp=isabellMatMultiply(proj,view);
    IsabellCascade cascades[ISABELL_CASCADE_COUNT];
    if (!isabellBuildCascades(&vp,0.1f,40,(IsabellVec3){0,1,0},512,0.65f,10,cascades)) return 10;
    float previous=0.1f;
    for (int i=0;i<ISABELL_CASCADE_COUNT;i++) {
        if (cascades[i].nearDistance!=previous || !(cascades[i].farDistance>previous)) return 11;
        for (int j=0;j<16;j++) if (!isfinite(cascades[i].lightViewProjection.m[j])) return 12;
        previous=cascades[i].farDistance;
    }
    if (previous!=40 || isabellBuildCascades(&vp,0.1f,40,(IsabellVec3){0,0,0},512,0.65f,10,cascades)) return 13;
    puts("Render, visibility, sprite, graph and cascade helpers passed");
    return 0;
}
