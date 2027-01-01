#ifndef ISABELL_FRAME_H_
#define ISABELL_FRAME_H_
#include "isabell_pool.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellFrameScheduler IsabellFrameScheduler;
/* One to three frames in flight. Optional persistently mapped upload storage
   is divided equally into per-frame regions. Usage describes how the buffer
   will be consumed. All calls must be externally synchronized with queue use. */
IsabellResult isabellCreateFrameScheduler(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t framesInFlight,IsabellDeviceSize bytesPerFrame,IsabellBufferUsageFlags usage,
    IsabellFrameScheduler** out);
/* Wait only for the slot being recycled. timeoutNs=0 polls, UINT64_MAX waits.
   On timeout, retry later. On success the command buffer is already recording. */
IsabellResult isabellBeginFrame(IsabellFrameScheduler* scheduler,uint64_t timeoutNs,
    IsabellCommandBuffer* commands,uint32_t* frameIndex);
typedef struct IsabellFrameSubmitInfo {
    uint32_t waitCount;
    const IsabellSemaphore* waitSemaphores;
    const IsabellPipelineStageFlags* waitStages;
    uint32_t signalCount;
    const IsabellSemaphore* signalSemaphores;
} IsabellFrameSubmitInfo;
/* Ends recording and submits without waiting for the queue. NULL means no
   semaphores. The caller owns presentation and semaphore lifetimes. */
IsabellResult isabellSubmitFrame(IsabellFrameScheduler* scheduler,const IsabellFrameSubmitInfo* info);
/* Discard a recording without submitting. */
void isabellCancelFrame(IsabellFrameScheduler* scheduler);
/* Wait for one slot's last submission. Zero timeout polls. */
IsabellResult isabellWaitFrameSlot(IsabellFrameScheduler* scheduler,uint32_t index,uint64_t timeoutNs);
typedef struct IsabellFrameUpload {
    IsabellBuffer buffer;
    IsabellDeviceSize offset,size;
    void* mapped;
} IsabellFrameUpload;
/* Bump allocation from the current frame's coherent upload region. Alignment
   must satisfy the device limits for the intended use. Memory expires when
   the frame slot is reused. No allocations are made on the heap per call. */
int isabellAllocateFrameUpload(IsabellFrameScheduler* scheduler,IsabellDeviceSize size,
    IsabellDeviceSize alignment,IsabellFrameUpload* out);
void isabellDestroyFrameScheduler(IsabellFrameScheduler* scheduler);
#ifdef __cplusplus
}
#endif
#endif
