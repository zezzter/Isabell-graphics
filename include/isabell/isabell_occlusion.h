#ifndef ISABELL_OCCLUSION_H_
#define ISABELL_OCCLUSION_H_
#include "isabell_pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellOcclusionQueries {
    IsabellQueryPool pool;
    uint32_t count;
    uint64_t revision;
} IsabellOcclusionQueries;
/* Use one pool per in-flight frame. A proxy pipeline must depth-test against
   existing opaque depth, with disableDepthWrite and disableColorWrite set. */
IsabellResult isabellCreateOcclusionQueries(const IsabellGraphicsDevice* device,uint32_t count,IsabellOcclusionQueries* out);
void isabellDestroyOcclusionQueries(const IsabellGraphicsDevice* device,IsabellOcclusionQueries* queries);
/* Reset outside a render pass, after previous use has completed. revision must
   change when the camera, occluders or tested bounds change. */
void isabellCmdResetOcclusionQueries(IsabellCommandBuffer cmd,IsabellOcclusionQueries* queries,uint64_t revision);
/* Begin/end inside a depth-enabled render pass around a conservative bounds draw. */
void isabellCmdBeginOcclusionQuery(IsabellCommandBuffer cmd,const IsabellOcclusionQueries* queries,uint32_t index);
void isabellCmdEndOcclusionQuery(IsabellCommandBuffer cmd,const IsabellOcclusionQueries* queries,uint32_t index);
/* Call after the submission containing reset and queries has completed.
   Unavailable or stale results are visible. Retest culled objects periodically.
   Bounds intersecting the camera/near plane should always be treated as visible. */
IsabellResult isabellReadOcclusion(const IsabellGraphicsDevice* device,const IsabellOcclusionQueries* queries,
    uint64_t revision,uint8_t* visible,uint32_t count);
#ifdef __cplusplus
}
#endif
#endif
