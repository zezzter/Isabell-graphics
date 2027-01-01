#include "isabell_gltf_scene.h"
#include "isabell_gltf.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x); return 1; } } while (0)
#define NEAR(a,b) (fabsf((a)-(b))<0.0001f)
int main(int argc,char** argv) {
    CHECK(argc==2);
    IsabellGltfScene scene;
    CHECK(isabellLoadGltfScene(argv[1],&scene));
    CHECK(scene.nodeCount==3 && scene.skinCount==1 && scene.clipCount==2);
    IsabellJointPose poses[3]; IsabellMat4 world[3],skin[1];
    CHECK(isabellEvaluateGltfScene(&scene,0,0.5f,0,poses,world,3));
    CHECK(NEAR(world[0].m[12],3) && NEAR(world[1].m[12],4) && NEAR(world[2].m[13],2));
    CHECK(poses[1].scale[0]==1);
    CHECK(isabellBuildGltfSkinMatrices(&scene,1,world,skin,1));
    CHECK(NEAR(skin[0].m[12],-1) && NEAR(skin[0].m[13],2));
    CHECK(isabellEvaluateGltfScene(&scene,0,1.5f,1,poses,world,3) && NEAR(world[0].m[12],3));
    CHECK(isabellEvaluateGltfScene(&scene,1,0.5f,0,poses,world,3));
    CHECK(NEAR(fabsf(poses[1].rotation[2]),0.7071068f));
    CHECK(!isabellEvaluateGltfScene(&scene,2,0,0,poses,world,3));
    isabellDestroyGltfScene(&scene);
    IsabellGltfAsset asset;
    CHECK(isabellLoadGltf(argv[1],&asset));
    CHECK(asset.primitiveCount==1 && asset.primitives[0].joints && asset.primitives[0].weights);
    CHECK(asset.primitives[0].weights[1][0]==1);
    isabellDestroyGltf(&asset);
    puts("glTF scene and animation passed"); return 0;
}
