#include "isabell_reflection.h"
#include "isabell_buffer_graph.h"
#include <assert.h>
#include <string.h>
static IsabellResult record(IsabellCommandBuffer cmd,void* data) {
    (void)cmd; (void)data; return ISABELL_SUCCESS;
}
int main(void) {
    /* Minimal instruction stream with a uniform block at set 2, binding 4. */
    const uint32_t words[]={
        0x07230203,0x00010000,0,10,0,
        (4u<<16)|15,0,1,0,
        (3u<<16)|71,2,2,
        (4u<<16)|71,4,34,2,
        (4u<<16)|71,4,33,4,
        (2u<<16)|30,2,
        (4u<<16)|32,3,2,2,
        (4u<<16)|59,3,4,2
    };
    IsabellReflectedBinding b[2]; uint32_t count=2;
    assert(isabellReflectBindings(words,sizeof(words)/4,b,&count)==ISABELL_SUCCESS);
    assert(count==1 && b[0].set==2 && b[0].binding==4 && b[0].count==1);
    assert(b[0].type==ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER && b[0].stages==ISABELL_SHADER_STAGE_VERTEX_BIT);
    IsabellReflectedBinding fragment=b[0], merged;
    fragment.stages=ISABELL_SHADER_STAGE_FRAGMENT_BIT; count=1;
    assert(isabellMergeBindings(b,1,&fragment,1,&merged,&count)==ISABELL_SUCCESS);
    assert(count==1 && merged.stages==(ISABELL_SHADER_STAGE_VERTEX_BIT|ISABELL_SHADER_STAGE_FRAGMENT_BIT));
    fragment.count=2; count=1;
    assert(isabellMergeBindings(b,1,&fragment,1,&merged,&count)!=ISABELL_SUCCESS);
    IsabellGraphBufferUse uses[2]={{0,ISABELL_BUFFER_COMPUTE_WRITE,ISABELL_BUFFER_COMPUTE_WRITE},
        {0,ISABELL_BUFFER_VERTEX,ISABELL_BUFFER_VERTEX}};
    IsabellBufferPass passes[2]={{{0,record,NULL},1,&uses[0]},{{1,record,NULL},1,&uses[1]}};
    IsabellBufferGraph graph;
    assert(isabellCompileBufferGraph(passes,2,1,&graph)==ISABELL_SUCCESS);
    assert(graph.order.order[0]==0 && graph.order.order[1]==1);
    passes[0].pass.dependsOn=2;
    assert(isabellCompileBufferGraph(passes,2,1,&graph)!=ISABELL_SUCCESS);
    return 0;
}
