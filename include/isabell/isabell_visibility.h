#ifndef ISABELL_VISIBILITY_H_
#define ISABELL_VISIBILITY_H_
#include "isabell_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellPlane { float x,y,z,d; } IsabellPlane;
typedef struct IsabellFrustum { IsabellPlane planes[6]; } IsabellFrustum;
typedef struct IsabellAabb { IsabellVec3 min,max; } IsabellAabb;
/* Extracts world-space planes from a Vulkan [0,1] clip-depth view-projection. */
int isabellExtractFrustum(const IsabellMat4* viewProjection, IsabellFrustum* out);
int isabellFrustumIntersectsAabb(const IsabellFrustum* frustum,const IsabellAabb* bounds);
int isabellFrustumIntersectsSphere(const IsabellFrustum* frustum,IsabellVec3 center,float radius);
/* thresholds has levelCount-1 increasing positive distances. Hysteresis is [0,0.49]. */
uint32_t isabellSelectLod(float distance,const float* thresholds,uint32_t levelCount,uint32_t previous,float hysteresis);
/* One indexed indirect command. Buffer requires INDIRECT_BUFFER usage. */
void isabellCmdDrawIndexedIndirectOne(IsabellCommandBuffer cmd,IsabellBuffer buffer,IsabellDeviceSize offset);
#ifdef __cplusplus
}
#endif
#endif
