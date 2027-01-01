#ifndef ISABELL_SCENE_H_
#define ISABELL_SCENE_H_
#include "isabell_pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Column-major matrices, right-handed coordinates, depth range [0, 1]. */
typedef struct IsabellMat4 { float m[16]; } IsabellMat4;
typedef struct IsabellVec3 { float x, y, z; } IsabellVec3;
IsabellMat4 isabellMatIdentity(void);
/* Invert a column-major matrix. Returns zero for singular/nonfinite input. */
int isabellMatInverse(const IsabellMat4* matrix,IsabellMat4* inverse);
IsabellMat4 isabellMatMultiply(IsabellMat4 a, IsabellMat4 b);
IsabellMat4 isabellMatRotationY(float radians);
IsabellMat4 isabellMatRotationX(float radians);
IsabellMat4 isabellMatPerspective(float verticalRadians, float aspect, float nearPlane, float farPlane);
IsabellMat4 isabellMatLookAt(IsabellVec3 eye, IsabellVec3 target, IsabellVec3 up);
/* Bind within a render pass. Index type must match uploaded data. */
void isabellCmdBindMesh(IsabellCommandBuffer cmd, IsabellBuffer vertices, IsabellDeviceSize vertexOffset,
    IsabellBuffer indices, IsabellDeviceSize indexOffset, IsabellIndexType indexType);
void isabellCmdDrawIndexedMesh(IsabellCommandBuffer cmd, uint32_t indexCount);
void isabellCmdSceneConstants(IsabellCommandBuffer cmd, const IsabellGraphicsPipeline* pipeline,
    const IsabellMat4* mvp, const IsabellMat4* model);
#ifdef __cplusplus
}
#endif
#endif
