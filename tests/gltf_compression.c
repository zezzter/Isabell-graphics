#include "isabell/isabell_gltf.h"
#include <math.h>
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    IsabellGltfAsset a={0};
    if (!isabellLoadGltf(argv[1],&a)) return 2;
    int ok=a.primitiveCount==1 && a.primitives[0].vertexCount==3 && a.primitives[0].indexCount==3;
    if (ok) {
        float x=0,y=0;
        for (int i=0;i<3;i++) {
            x+=a.primitives[0].vertices[i].position[0]; y+=a.primitives[0].vertices[i].position[1];
            if (a.primitives[0].indices[i]>=3) ok=0;
        }
        if (fabsf(x-1)>0.01f || fabsf(y-1)>0.01f) ok=0;
    }
    isabellDestroyGltf(&a); return ok?0:3;
}
