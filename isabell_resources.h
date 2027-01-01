#ifndef ISABELL_RESOURCES_H_
#define ISABELL_RESOURCES_H_
#include "isabell_runtime.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct IsabellBufferResource {
    IsabellBuffer buffer;
    IsabellDeviceMemory memory;
    IsabellDeviceSize size;
} IsabellBufferResource;

/* Create a device buffer. Optional initial data is uploaded synchronously.
   Use graphics-device and physical-device handles from the same adapter. */
IsabellResult isabellCreateBufferResource(IsabellPhysicalDevice physical,
    const IsabellGraphicsDevice* device, IsabellDeviceSize size,
    IsabellBufferUsageFlags usage, const void* initialData, IsabellBufferResource* out);
/* The caller must ensure the GPU no longer uses this resource. */
void isabellDestroyBufferResource(const IsabellGraphicsDevice* device, IsabellBufferResource* resource);

/* SPIR-V must be aligned as uint32_t words. */
IsabellResult isabellLoadShaderSpirv(const IsabellGraphicsDevice* device,
    const uint32_t* words, size_t byteSize, IsabellShaderModule* out);
void isabellReleaseShader(const IsabellGraphicsDevice* device, IsabellShaderModule module);

#ifdef __cplusplus
}
#endif
#endif
