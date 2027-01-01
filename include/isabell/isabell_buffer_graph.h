#ifndef ISABELL_BUFFER_GRAPH_H_
#define ISABELL_BUFFER_GRAPH_H_
#include "isabell_graph.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum IsabellGraphBufferState {
    ISABELL_BUFFER_UNDEFINED=0, ISABELL_BUFFER_TRANSFER_READ, ISABELL_BUFFER_TRANSFER_WRITE,
    ISABELL_BUFFER_COMPUTE_READ, ISABELL_BUFFER_COMPUTE_WRITE, ISABELL_BUFFER_COMPUTE_READ_WRITE,
    ISABELL_BUFFER_VERTEX, ISABELL_BUFFER_INDEX, ISABELL_BUFFER_INDIRECT, ISABELL_BUFFER_UNIFORM
} IsabellGraphBufferState;
typedef struct IsabellGraphBuffer {
    IsabellBuffer buffer;
    IsabellDeviceSize offset,size;
    IsabellGraphBufferState initialState;
} IsabellGraphBuffer;
typedef struct IsabellGraphBufferUse {
    uint32_t index;
    IsabellGraphBufferState entryState,exitState;
} IsabellGraphBufferUse;
typedef struct IsabellBufferPass {
    IsabellGraphPass pass;
    uint32_t useCount;
    const IsabellGraphBufferUse* uses;
} IsabellBufferPass;
typedef struct IsabellBufferGraph { IsabellRenderGraph order; uint32_t bufferCount; } IsabellBufferGraph;
/* Single queue, up to 64 non-overlapping buffer ranges. Passes perform any
   transition between their declared entry and exit states. */
IsabellResult isabellCompileBufferGraph(const IsabellBufferPass* passes,uint32_t count,uint32_t buffers,IsabellBufferGraph* out);
IsabellResult isabellRecordBufferGraph(IsabellCommandBuffer cmd,const IsabellBufferGraph* graph,
    const IsabellBufferPass* passes,const IsabellGraphBuffer* buffers);
#ifdef __cplusplus
}
#endif
#endif
