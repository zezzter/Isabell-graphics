#ifndef ISABELL_CULLING_H_
#define ISABELL_CULLING_H_
#include "isabell_compute.h"
#include "isabell_visibility.h"
#ifdef __cplusplus
extern "C" {
#endif
/* GPU shader contract: binding 0 = vec4 world-space spheres (xyz, radius),
   binding 1 = uint visible IDs, binding 2 = indexed indirect command.
   All use storage buffers. Binding 2 also needs INDIRECT and TRANSFER_DST.
   The compute shader uses a 100-byte push range and workgroups of 64. */
typedef struct IsabellCullingBuffers {
    IsabellBuffer visible, indirect;
    IsabellDeviceSize visibleOffset, indirectOffset;
} IsabellCullingBuffers;
/* Bind the matching descriptor set and compute pipeline. The indirect command
   must be initialized with indexCount/firstIndex/vertexOffset/firstInstance.
   Only instanceCount is reset. Output capacity must be at least objectCount.
   Call outside a render pass on a graphics+compute queue. */
IsabellResult isabellCmdCullSpheres(IsabellCommandBuffer cmd,const IsabellComputePipeline* pipeline,
    IsabellDescriptorSet set,const IsabellFrustum* frustum,uint32_t objectCount,const IsabellCullingBuffers* buffers);
#ifdef __cplusplus
}
#endif
#endif
