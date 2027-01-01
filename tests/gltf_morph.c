#include "isabell/isabell_gltf.h"
#include "isabell/isabell_gltf_scene.h"
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#undef NDEBUG
static int near(float a,float b) { return fabsf(a-b)<0.001f; }
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    IsabellGltfAsset a={0}; IsabellGltfScene s={0};
    if (!isabellLoadGltf(argv[1],&a) || !isabellLoadGltfScene(argv[1],&s)) return 2;
    assert(a.primitiveCount==1 && a.primitives[0].morphTargetCount==2);
    float w[2]; assert(isabellEvaluateGltfMorphWeights(&s,-1,0,0,0,w,2));
    assert(near(w[0],0.5f) && near(w[1],0.5f));
    assert(isabellEvaluateGltfMorphWeights(&s,-1,0,0,1,w,2));
    assert(near(w[0],0.25f) && near(w[1],0.75f));
    assert(isabellEvaluateGltfMorphWeights(&s,0,1,0,0,w,2));
    assert(near(w[0],0.5f) && near(w[1],0.5f));
    IsabellGltfVertex v[3]; assert(isabellApplyGltfMorphs(&a.primitives[0],w,2,v,3));
    assert(near(v[0].position[0],0.5f) && near(v[0].position[2],0.5f));
    assert(isabellEvaluateGltfMorphWeights(&s,1,1,0,0,w,2) && near(w[0],0) && near(w[1],1));
    assert(isabellEvaluateGltfMorphWeights(&s,2,1,0,0,w,2) && near(w[0],0.5f) && near(w[1],0.5f));
    assert(isabellEvaluateGltfMorphWeights(&s,0,3,1,0,w,2) && near(w[0],0.5f));
    assert(!isabellEvaluateGltfMorphWeights(&s,0,1,0,0,w,1));
    isabellDestroyGltfScene(&s); isabellDestroyGltf(&a); return 0;
}
