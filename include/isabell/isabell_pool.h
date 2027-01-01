#ifndef ISABELL_POOL_H_
#define ISABELL_POOL_H_
#include "isabell_runtime.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Persistently mapped, host-coherent buffer arena. Calls are not thread-safe. */
typedef struct IsabellBufferPool IsabellBufferPool;
typedef struct IsabellBufferSlice {
    IsabellDeviceSize offset, size;
    void* mapped;
    uint64_t id;
} IsabellBufferSlice;
IsabellResult isabellCreateBufferPool(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    IsabellDeviceSize capacity, IsabellBufferUsageFlags usage, IsabellBufferPool** out);
/* Device-local arena for reusable GPU buffers. Slices have mapped == NULL.
   Usage includes TRANSFER_DST for uploads. */
IsabellResult isabellCreateDeviceBufferPool(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* device,
    IsabellDeviceSize capacity, IsabellBufferUsageFlags usage, IsabellBufferPool** out);
/* Synchronous staging upload. Finish previous GPU use of the slice first. */
IsabellResult isabellUploadDevicePoolSlice(IsabellBufferPool* pool, const IsabellBufferSlice* slice,
    const void* data, size_t bytes);
IsabellBuffer isabellGetPoolBuffer(const IsabellBufferPool* pool);
typedef struct IsabellPoolStats {
    IsabellDeviceSize capacity,allocated,freeBytes,largestFree,deviceAllocationBytes;
    uint32_t liveSlices;
} IsabellPoolStats;
/* Logical slice usage and Vulkan allocation size. The pool is fixed capacity. */
int isabellGetPoolStats(const IsabellBufferPool* pool,IsabellPoolStats* out);
/* Alignment is in bytes. Use device limits when allocating uniform/storage data. */
IsabellResult isabellAllocatePoolSlice(IsabellBufferPool* pool, IsabellDeviceSize size,
    IsabellDeviceSize alignment, IsabellBufferSlice* out);
/* GPU use must have completed before release or overwriting a slice. */
int isabellReleasePoolSlice(IsabellBufferPool* pool, IsabellBufferSlice* slice);
/* GPU use must have completed before destruction. */
void isabellDestroyBufferPool(IsabellBufferPool* pool);
#ifdef __cplusplus
}
#endif
#endif
