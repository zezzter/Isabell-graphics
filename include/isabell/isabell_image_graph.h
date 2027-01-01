#ifndef ISABELL_IMAGE_GRAPH_H_
#define ISABELL_IMAGE_GRAPH_H_
#include "isabell_graph.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Single graphics queue, whole declared subresource range per resource. */
typedef enum IsabellGraphImageState {
    ISABELL_GRAPH_UNDEFINED=0, ISABELL_GRAPH_COLOR, ISABELL_GRAPH_DEPTH,
    ISABELL_GRAPH_SAMPLED, ISABELL_GRAPH_COPY_SRC, ISABELL_GRAPH_COPY_DST,
    ISABELL_GRAPH_PRESENT
} IsabellGraphImageState;
typedef struct IsabellGraphImage {
    IsabellImage image;
    IsabellImageSubresourceRange range;
    IsabellGraphImageState initialState;
} IsabellGraphImage;
typedef struct IsabellGraphImageUse {
    uint32_t imageIndex;
    IsabellGraphImageState entryState, exitState;
} IsabellGraphImageUse;
typedef struct IsabellImagePass {
    IsabellGraphPass pass;
    uint32_t useCount;
    const IsabellGraphImageUse* uses;
} IsabellImagePass;
typedef struct IsabellImageGraph {
    IsabellRenderGraph order;
    uint32_t imageCount;
} IsabellImageGraph;
/* Pass callbacks must leave each image in its declared exit state. */
IsabellResult isabellCompileImageGraph(const IsabellImagePass* passes,uint32_t passCount,
    uint32_t imageCount,IsabellImageGraph* out);
/* Images must be in initialState on entry. Use separate resources for overlapping frames. */
IsabellResult isabellRecordImageGraph(IsabellCommandBuffer cmd,const IsabellImageGraph* graph,
    const IsabellImagePass* passes,const IsabellGraphImage* images);
#ifdef __cplusplus
}
#endif
#endif
