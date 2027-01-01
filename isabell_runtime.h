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

typedef struct IsabellCommands {
    IsabellCommandPool pool;
    IsabellCommandBuffer buffer;
} IsabellCommands;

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

/* Commands must be destroyed before their graphics device. */
IsabellResult isabellCreateCommands(const IsabellGraphicsDevice* device, IsabellCommands* commands);
IsabellResult isabellBeginCommands(const IsabellCommands* commands);
IsabellResult isabellEndCommands(const IsabellCommands* commands);
/* Submit one recorded buffer and wait for the graphics queue to finish. */
IsabellResult isabellSubmitCommands(const IsabellGraphicsDevice* device, const IsabellCommands* commands);
void isabellDestroyCommands(const IsabellGraphicsDevice* device, IsabellCommands* commands);

#ifdef __cplusplus
}
#endif
#endif
