#ifndef ISABELL_CLUSTERED_H_
#define ISABELL_CLUSTERED_H_
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellClusterGrid {
    uint32_t x,y,z;
    float nearPlane,farPlane,verticalFov,aspect;
} IsabellClusterGrid;
/* View-space light position, radius, linear RGB and intensity. */
typedef struct IsabellClusterLight { float positionRadius[4],colorIntensity[4]; } IsabellClusterLight;
/* std430-compatible cluster range. */
typedef struct IsabellClusterRange { uint32_t offset,count; } IsabellClusterRange;
size_t isabellClusterCount(IsabellClusterGrid grid);
/* Camera looks down -Z. Z slices are logarithmic. Conservative sphere/AABB
   intersection. ranges needs clusterCount entries. With indices=NULL, returns
   required index count in *required. Repeat with sufficient storage to fill.
   Return 0 on invalid input or insufficient capacity. */
int isabellBuildLightClusters(IsabellClusterGrid grid,const IsabellClusterLight* lights,uint32_t lightCount,
    IsabellClusterRange* ranges,size_t rangeCapacity,uint32_t* indices,size_t indexCapacity,size_t* required);
/* Same builder with caller-owned scratch of lightCount uint32_t entries.
   Use this in a frame loop to avoid allocating the depth-bin list. */
int isabellBuildLightClustersWithScratch(IsabellClusterGrid grid,const IsabellClusterLight* lights,
    uint32_t lightCount,IsabellClusterRange* ranges,size_t rangeCapacity,uint32_t* indices,
    size_t indexCapacity,size_t* required,uint32_t* scratch,size_t scratchCapacity);
#ifdef __cplusplus
}
#endif
#endif
