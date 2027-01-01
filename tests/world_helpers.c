#include "isabell_world.h"
#include "isabell_virtual_texture.h"
#include "isabell_gltf.h"
#include <math.h>
#include <stdio.h>
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr,"Failed at line %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(int argc,char** argv) {
    REQUIRE(argc==3);
    REQUIRE(isabellTerrainLod(10,10,4)==0);
    REQUIRE(isabellTerrainLod(21,10,4)==1);
    REQUIRE(isabellTerrainLod(1000,10,4)==3);
    float heights[]={0,1,2,3}; IsabellTerrainVertex vertices[4]; uint32_t indices[6];
    REQUIRE(isabellBuildTerrainGrid(1,2,heights,vertices,4,indices,6));
    REQUIRE(vertices[3].x==2 && vertices[3].y==3 && vertices[3].z==2);
    REQUIRE(indices[0]==0 && indices[1]==2 && indices[5]==3);
    REQUIRE(!isabellBuildTerrainGrid(1,2,heights,vertices,3,indices,6));
    uint32_t reduced[6];
    REQUIRE(isabellClusterMeshLod(vertices,4,indices,6,0.1f,reduced,6)==6);
    REQUIRE(isabellClusterMeshLod(vertices,4,indices,6,100,reduced,6)==0);
    IsabellJointPose a={.rotation={0,0,0,1},.scale={1,1,1}};
    IsabellJointPose b={.translation={4,0,0},.rotation={0,0,0,-1},.scale={3,3,3}},c;
    isabellBlendJointPoses(&a,&b,0.5f,&c,1);
    REQUIRE(c.translation[0]==2 && c.scale[0]==2 && fabsf(c.rotation[3])==1);
    IsabellJointPose poses[2]={a,c}; int32_t parents[2]={-1,0}; IsabellMat4 matrices[2];
    REQUIRE(isabellBuildJointMatrices(poses,parents,2,matrices));
    REQUIRE(matrices[1].m[12]==2 && matrices[1].m[0]==2);
    parents[0]=1; REQUIRE(!isabellBuildJointMatrices(poses,parents,2,matrices));
    IsabellMat4 identity=isabellMatIdentity(); float uv[2];
    REQUIRE(isabellProjectDecal(&identity,(IsabellVec3){0,0,0},uv) && uv[0]==0.5f);
    REQUIRE(!isabellProjectDecal(&identity,(IsabellVec3){1,0,0},uv));
    IsabellPageSlot slots[2]={0}; IsabellVirtualPage e; uint32_t slot; int evict,upload;
    REQUIRE(isabellRequestVirtualPage(slots,2,(IsabellVirtualPage){0,0,0},1,&slot,&e,&evict,&upload) && upload && !evict);
    REQUIRE(isabellRequestVirtualPage(slots,2,(IsabellVirtualPage){1,0,0},1,&slot,&e,&evict,&upload));
    REQUIRE(!isabellRequestVirtualPage(slots,2,(IsabellVirtualPage){2,0,0},1,&slot,&e,&evict,&upload));
    REQUIRE(isabellRequestVirtualPage(slots,2,(IsabellVirtualPage){2,0,0},2,&slot,&e,&evict,&upload) && evict && upload);
    REQUIRE(isabellRequestVirtualPage(slots,2,(IsabellVirtualPage){2,0,0},2,&slot,&e,&evict,&upload) && !upload);
    IsabellGltfAsset asset;
    REQUIRE(isabellLoadGltf(argv[1],&asset));
    REQUIRE(asset.primitiveCount==1 && asset.materialCount==1);
    REQUIRE(asset.primitives[0].vertexCount==3 && asset.primitives[0].indexCount==3);
    REQUIRE(asset.primitives[0].indices[2]==2 && asset.primitives[0].vertices[0].normal[2]>0.99f);
    REQUIRE(fabsf(asset.materials[0].metallic-0.3f)<0.0001f);
    isabellDestroyGltf(&asset);
    REQUIRE(isabellLoadGltf(argv[2],&asset));
    REQUIRE(asset.primitiveCount==1 && asset.primitives[0].indexCount==3);
    isabellDestroyGltf(&asset);
    REQUIRE(!isabellLoadGltf("/nonexistent/isabell.gltf",&asset));
    puts("World helper tests passed"); return 0;
}
