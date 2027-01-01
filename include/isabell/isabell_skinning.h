#ifndef ISABELL_SKINNING_H_
#define ISABELL_SKINNING_H_
#include "isabell_compute.h"
#ifdef __cplusplus
extern "C" {
#endif
/* std430 layout, four joint influences. Joint matrices are column-major
   skin matrices including inverse bind transforms. Weights sum to one. */
typedef struct IsabellSkinVertex {
    float position[4], normal[4];
    uint32_t joints[4];
    float weights[4];
} IsabellSkinVertex;
typedef struct IsabellSkinnedVertex { float position[4], normal[4]; } IsabellSkinnedVertex;
/* Set 0 bindings 0 input vertices, 1 joints, 2 output vertices.
   Output requires STORAGE_BUFFER and VERTEX_BUFFER usage. */
IsabellResult isabellCmdSkinVertices(IsabellCommandBuffer cmd,const IsabellComputePipeline* pipeline,
    IsabellDescriptorSet set,IsabellBuffer output,IsabellDeviceSize bytes,uint32_t vertexCount);
#ifdef __cplusplus
}
#endif
#endif
