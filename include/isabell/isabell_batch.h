#ifndef ISABELL_BATCH_H_
#define ISABELL_BATCH_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Positions use clip-space coordinates, with depth in [0,1]. */
typedef struct IsabellBatchVertex {
    float position[3], uv[2], color[4];
} IsabellBatchVertex;
typedef struct IsabellQuadBatch IsabellQuadBatch;
/* One batch per in-flight resource slot. Index data is uploaded once.
   Capacities up to 16384 quads use 16-bit indices. */
IsabellResult isabellCreateQuadBatch(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    uint32_t capacity, IsabellQuadBatch** out);
/* Call only after GPU use of this batch has completed. */
void isabellBeginQuadBatch(IsabellQuadBatch* batch);
/* Four corners in perimeter order. Returns zero when full. */
int isabellAddQuad(IsabellQuadBatch* batch, const IsabellBatchVertex corners[4]);
/* Record inside a compatible render pass after binding the pipeline. */
void isabellCmdDrawQuadBatch(IsabellCommandBuffer command, const IsabellQuadBatch* batch);
void isabellDestroyQuadBatch(const IsabellGraphicsDevice* device, IsabellQuadBatch* batch);
#ifdef __cplusplus
}
#endif
#endif
