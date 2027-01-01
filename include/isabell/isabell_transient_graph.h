#ifndef ISABELL_TRANSIENT_GRAPH_H_
#define ISABELL_TRANSIENT_GRAPH_H_
#include "isabell_image_graph.h"
#include "isabell_images.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellTransientGraph IsabellTransientGraph;
typedef struct IsabellTransientImageDesc {
    uint32_t width,height;
    IsabellFormat format;
} IsabellTransientImageDesc;
/* Up to 64 passes and images. Passes are declared in logical execution order.
   Dependencies for image reads/writes are inferred. A transient image must
   first be written as COLOR. Supported states are COLOR, SAMPLED and COPY_SRC.
   A callback must leave each image in its entry state (entry == exit). */
IsabellResult isabellCreateTransientGraph(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellTransientImageDesc* images,uint32_t imageCount,const IsabellImagePass* passes,
    uint32_t passCount,IsabellDeviceSize allocationLimit,IsabellTransientGraph** out);
/* Logical images may share a view when their lifetimes do not overlap.
   Never access a transient image outside its declared pass lifetime. */
const IsabellImageResource* isabellGetTransientImage(const IsabellTransientGraph* graph,uint32_t index);
IsabellDeviceSize isabellTransientGraphBytes(const IsabellTransientGraph* graph);
uint32_t isabellTransientGraphSlots(const IsabellTransientGraph* graph);
/* Images begin with discarded contents. Use one graph per in-flight frame,
   or finish previous GPU use before recording/executing it again. */
IsabellResult isabellRecordTransientGraph(IsabellCommandBuffer cmd,const IsabellTransientGraph* graph);
void isabellDestroyTransientGraph(IsabellTransientGraph* graph);
#ifdef __cplusplus
}
#endif
#endif
