#ifndef ISABELL_RUNTIME_H_
#define ISABELL_RUNTIME_H_

#include "isabell.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IsabellContext {
    IsabellInstance instance;
} IsabellContext;

typedef struct IsabellGraphicsDevice {
    IsabellDevice handle;
    IsabellQueue graphicsQueue;
    uint32_t graphicsQueueFamily;
} IsabellGraphicsDevice;

/* Initialize a Vulkan-backed context. Destroy it after successful creation. */
IsabellResult isabellCreateContext(IsabellContext* context, const char* applicationName);
void isabellDestroyContext(IsabellContext* context);

/* Uses Vulkan's two-call enumeration convention. */
IsabellResult isabellEnumerateAdapters(const IsabellContext* context,
                                      uint32_t* count,
                                      IsabellPhysicalDevice* adapters);

/* Create a logical device with one graphics queue. */
IsabellResult isabellCreateGraphicsDevice(IsabellPhysicalDevice physicalDevice,
                                          IsabellGraphicsDevice* device);
void isabellDestroyGraphicsDevice(IsabellGraphicsDevice* device);

#ifdef __cplusplus
}
#endif
#endif
