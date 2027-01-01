#ifndef ISABELL_GRAPH_H_
#define ISABELL_GRAPH_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif
/* CPU scheduling only. Passes own GPU resource transitions and synchronization. */
typedef IsabellResult (*IsabellGraphRecord)(IsabellCommandBuffer cmd, void* data);
typedef struct IsabellGraphPass {
    uint64_t dependsOn; /* bit i means pass i must run first */
    IsabellGraphRecord record;
    void* data;
} IsabellGraphPass;
typedef struct IsabellRenderGraph {
    uint32_t count;
    uint32_t order[64];
} IsabellRenderGraph;
IsabellResult isabellCompileRenderGraph(const IsabellGraphPass* passes, uint32_t count, IsabellRenderGraph* out);
/* Pass definitions and dependencies must remain unchanged after compilation. */
IsabellResult isabellRecordRenderGraph(IsabellCommandBuffer cmd, const IsabellRenderGraph* graph,
    const IsabellGraphPass* passes);

typedef struct IsabellGpuTimer {
    IsabellQueryPool pool;
    float nanosecondsPerTick;
    uint32_t validBits;
} IsabellGpuTimer;
IsabellResult isabellCreateGpuTimer(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device, IsabellGpuTimer* out);
void isabellDestroyGpuTimer(const IsabellGraphicsDevice* device, IsabellGpuTimer* timer);
/* Reset before recording; do not reuse while an earlier submission is in flight. */
void isabellCmdBeginGpuTimer(IsabellCommandBuffer cmd, const IsabellGpuTimer* timer);
void isabellCmdEndGpuTimer(IsabellCommandBuffer cmd, const IsabellGpuTimer* timer);
/* Returns NOT_READY without blocking until both timestamps are available. */
IsabellResult isabellReadGpuTimer(const IsabellGraphicsDevice* device, const IsabellGpuTimer* timer, double* milliseconds);
#ifdef __cplusplus
}
#endif
#endif
