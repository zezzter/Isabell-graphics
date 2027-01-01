#ifndef ISABELL_POOL_H_
#define ISABELL_POOL_H_
#include "isabell_runtime.h"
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
IsabellBuffer isabellGetPoolBuffer(const IsabellBufferPool* pool);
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
