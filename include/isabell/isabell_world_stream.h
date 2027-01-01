#ifndef ISABELL_WORLD_STREAM_H_
#define ISABELL_WORLD_STREAM_H_
#include "isabell_world.h"
#include "isabell_virtual_texture.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Append 4*cells lowered vertices to a regular grid. Indices contain only
   skirt triangles and reference the combined vertex array. Returns index
   count, or zero on invalid input / insufficient capacity. */
size_t isabellBuildTerrainSkirt(uint32_t cells,float depth,IsabellTerrainVertex* vertices,
    size_t vertexCapacity,uint32_t* indices,size_t indexCapacity);
/* thresholds contains levels-1 increasing positive distances. Hysteresis is
   a fraction [0,1). The caller retains the returned level between frames. */
uint32_t isabellSelectMeshLod(float distance,const float* thresholds,uint32_t levels,
    uint32_t current,float hysteresis);
/* Frame-major poses: keyCount * jointCount. Times must strictly increase.
   Loop wraps at the last key; otherwise time is clamped. Returns 0 on error. */
int isabellSampleJointAnimation(const float* times,const IsabellJointPose* poses,
    size_t keyCount,size_t jointCount,float time,int loop,IsabellJointPose* output,size_t capacity);
/* Project and fade near the box boundary. fadeFraction is the fraction of
   the half-extent used for a smooth fade (0 disables fading). */
float isabellDecalOpacity(const IsabellMat4* worldToDecal,IsabellVec3 position,float fadeFraction);
/* Sort feedback by mip, y, x and remove duplicates. Output capacity must
   cover the input count. Input and output may overlap. SIZE_MAX signals error. */
size_t isabellUniqueVirtualFeedback(const IsabellVirtualPage* input,size_t count,
    IsabellVirtualPage* output,size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
