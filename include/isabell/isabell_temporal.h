#ifndef ISABELL_TEMPORAL_H_
#define ISABELL_TEMPORAL_H_
#include "isabell_render.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Two history targets. The pipeline must write a single sampled color target
   with SHADER_READ_ONLY_OPTIMAL final layout. Use one pair per camera. */
typedef struct IsabellTemporalHistory {
    IsabellRenderTarget targets[2];
    uint32_t readIndex,frame;
    int valid;
} IsabellTemporalHistory;
IsabellResult isabellCreateTemporalHistory(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    const IsabellGraphicsPipeline* pipeline,uint32_t width,uint32_t height,IsabellFormat format,
    IsabellTemporalHistory* out);
void isabellDestroyTemporalHistory(const IsabellGraphicsDevice* device,IsabellTemporalHistory* history);
/* Invalidate on camera cuts or after changing resolution. */
void isabellInvalidateTemporalHistory(IsabellTemporalHistory* history);
/* Returns subpixel offsets in pixels, centered on zero. Convert to projection
   offsets using 2*offset / render extent with the projection's Y convention. */
void isabellTemporalJitter(uint32_t frame,float* x,float* y);
/* Call after recording a successful resolve. Synchronize GPU use of both
   targets before reusing them, including when multiple frames are in flight. */
void isabellAdvanceTemporalHistory(IsabellTemporalHistory* history);
/* Resolve descriptors: 0=current HDR, 1=previous HDR, 2=UV motion.
   First frame must still bind a valid sampled image at binding 1. */
IsabellResult isabellCreateTemporalDescriptors(const IsabellGraphicsDevice* device,
    IsabellImageView current,IsabellImageView previous,IsabellImageView velocity,
    IsabellSampler sampler,IsabellDescriptorResource* out);
/* Fragment push constant, 32 bytes. Jitter values are UV offsets applied
   to projected positions in current/previous frames. */
typedef struct IsabellTemporalParams {
    float jitter[4]; /* current xy, previous zw */
    float historyWeight;
    uint32_t valid;
    float padding[2];
} IsabellTemporalParams;
void isabellCmdTemporalParams(IsabellCommandBuffer cmd,const IsabellGraphicsPipeline* pipeline,
    const IsabellTemporalParams* params);
#ifdef __cplusplus
}
#endif
#endif
