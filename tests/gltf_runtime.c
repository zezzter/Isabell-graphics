#include "isabell/isabell_gltf_runtime.h"
#undef NDEBUG
#include <assert.h>
#include <math.h>
static int near(float a,float b) { return fabsf(a-b)<0.001f; }
int main(int argc,char** argv) {
    if (argc!=3) return 1;
    IsabellGltfAsset a={0}; IsabellGltfScene s={0};
    assert(isabellLoadGltf(argv[1],&a) && isabellLoadGltfScene(argv[1],&s));
    IsabellGltfPlayer* p=isabellCreateGltfPlayer(&s); assert(p);
    size_t first=99,count=99;
    assert(isabellGltfNodePrimitiveRange(&s,&a,0,&first,&count) && first==0 && count==1);
    assert(isabellPlayGltfClip(p,0,1,0,0) && isabellUpdateGltfPlayer(p,0));
    assert(isabellPlayGltfClip(p,1,1,0,2));
    assert(!isabellPlayGltfClip(p,2,1,0,1));
    assert(isabellUpdateGltfPlayer(p,1));
    const float* w=isabellGltfPlayerMorphWeights(p,0,&count);
    assert(w && count==2 && near(w[0],0.25f) && near(w[1],0.75f));
    IsabellGltfVertex vertices[3]; IsabellGltfBounds bounds;
    assert(isabellApplyGltfMorphs(&a.primitives[first],w,count,vertices,3));
    assert(isabellGltfWorldBounds(&a.primitives[first],vertices,NULL,0,&isabellGltfPlayerWorld(p)[0],&bounds));
    assert(near(bounds.min[0],0.25f) && near(bounds.max[0],1.25f) && near(bounds.min[2],0.75f));
    assert(isabellUpdateGltfPlayer(p,1));
    w=isabellGltfPlayerMorphWeights(p,0,&count); assert(near(w[0],1) && near(w[1],0));
    assert(!isabellUpdateGltfPlayer(p,-1));
    assert(isabellPlayGltfClip(p,0,-1,0,0) && isabellUpdateGltfPlayer(p,0.5f));
    w=isabellGltfPlayerMorphWeights(p,0,&count); assert(near(w[0],0.75f));
    isabellDestroyGltfPlayer(p); isabellDestroyGltfScene(&s); isabellDestroyGltf(&a);
    assert(isabellLoadGltf(argv[2],&a) && isabellLoadGltfScene(argv[2],&s));
    p=isabellCreateGltfPlayer(&s); assert(p);
    uint32_t node=0; while (node<s.nodeCount && s.nodes[node].skin<0) node++;
    assert(node<s.nodeCount);
    IsabellMat4 skin[2]; assert(isabellBuildGltfSkinMatrices(&s,node,isabellGltfPlayerWorld(p),skin,2));
    assert(isabellGltfNodePrimitiveRange(&s,&a,node,&first,&count));
    assert(isabellGltfWorldBounds(&a.primitives[first],NULL,skin,s.skins[s.nodes[node].skin].jointCount,
        &isabellGltfPlayerWorld(p)[node],&bounds));
    isabellDestroyGltfPlayer(p); isabellDestroyGltfScene(&s); isabellDestroyGltf(&a);
    return 0;
}
