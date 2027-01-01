#ifndef ISABELL_WORLD_H_
#define ISABELL_WORLD_H_
#include "isabell_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Terrain tiles cover a square in XZ. levels includes the full resolution.
   Neighbor levels must differ by at most one before stitching/skirting. */
uint32_t isabellTerrainLod(float distance,float baseDistance,uint32_t levels);
typedef struct IsabellTerrainVertex { float x,y,z; } IsabellTerrainVertex;
/* Build a regular grid of (cells+1)^2 vertices and 6*cells^2 indices.
   heights is a dense (cells+1)^2 row-major array. Caller owns all arrays. */
int isabellBuildTerrainGrid(uint32_t cells,float size,const float* heights,
    IsabellTerrainVertex* vertices,size_t vertexCapacity,uint32_t* indices,size_t indexCapacity);
/* Vertex clustering preserves original vertex indices. Degenerate triangles
   are removed. Output capacity must be at least indexCount. Returns 0 on error
   or if every triangle collapses. Does not preserve UV seams or topology. */
size_t isabellClusterMeshLod(const IsabellTerrainVertex* vertices,uint32_t vertexCount,
    const uint32_t* indices,size_t indexCount,float cellSize,uint32_t* output,size_t capacity);
/* Unit quaternion in xyzw order. Translation and scale are linear, rotation
   uses shortest-path normalized interpolation. t is clamped to [0,1]. */
typedef struct IsabellJointPose { float translation[3],rotation[4],scale[3]; } IsabellJointPose;
IsabellMat4 isabellJointPoseMatrix(const IsabellJointPose* pose);
void isabellBlendJointPoses(const IsabellJointPose* a,const IsabellJointPose* b,
    float t,IsabellJointPose* output,size_t jointCount);
/* Local TRS to column-major matrices. Parents must precede children, with
   -1 for roots. Returns 0 for invalid parent indices. */
int isabellBuildJointMatrices(const IsabellJointPose* poses,const int32_t* parents,
    size_t count,IsabellMat4* world);
/* Convert world position to projector-local decal UV. Projector maps a unit
   box [-0.5,0.5]^3 to world. Returns 0 outside the box. */
int isabellProjectDecal(const IsabellMat4* worldToDecal,IsabellVec3 position,float uv[2]);
#ifdef __cplusplus
}
#endif
#endif
