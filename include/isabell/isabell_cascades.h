#ifndef ISABELL_CASCADES_H_
#define ISABELL_CASCADES_H_
#include "isabell_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
#define ISABELL_CASCADE_COUNT 4
typedef struct IsabellCascade {
    IsabellMat4 lightViewProjection;
    float nearDistance, farDistance;
} IsabellCascade;
/* Camera VP uses Vulkan clip depth [0,1]. Light direction points toward
   the light. Distances are positive camera-space depths. Lambda blends
   uniform and logarithmic splits in [0,1]. Padding includes off-screen casters. */
int isabellBuildCascades(const IsabellMat4* cameraViewProjection,float nearDistance,float farDistance,
    IsabellVec3 lightDirection,uint32_t resolution,float lambda,float depthPadding,
    IsabellCascade out[ISABELL_CASCADE_COUNT]);
#ifdef __cplusplus
}
#endif
#endif
