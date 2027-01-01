#include "isabell_runtime.h"
#include <stdlib.h>

IsabellResult isabellCreateContext(IsabellContext* context, const char* applicationName) {
    if (!context) return ISABELL_ERROR_INITIALIZATION_FAILED;
    context->instance = ISABELL_NULL_HANDLE;
    IsabellApplicationInfo app = {0};
    app.sType = ISABELL_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = applicationName ? applicationName : "Isabell application";
    app.apiVersion = ISABELL_API_VERSION_1_0;
    IsabellInstanceCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;
    return isabellCreateInstance(&info, NULL, &context->instance);
}

void isabellDestroyContext(IsabellContext* context) {
    if (context && context->instance != ISABELL_NULL_HANDLE) {
        isabellDestroyInstance(context->instance, NULL);
        context->instance = ISABELL_NULL_HANDLE;
    }
}

IsabellResult isabellEnumerateAdapters(const IsabellContext* context,
                                      uint32_t* count,
                                      IsabellPhysicalDevice* adapters) {
    if (!context || context->instance == ISABELL_NULL_HANDLE || !count)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    return isabellEnumeratePhysicalDevices(context->instance, count, adapters);
}

IsabellResult isabellCreateGraphicsDevice(IsabellPhysicalDevice physicalDevice,
                                          IsabellGraphicsDevice* device) {
    if (!device || physicalDevice == ISABELL_NULL_HANDLE)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    device->handle = ISABELL_NULL_HANDLE;
    device->graphicsQueue = ISABELL_NULL_HANDLE;
    device->graphicsQueueFamily = 0;
    uint32_t count = 0;
    isabellGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, NULL);
    if (!count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellQueueFamilyProperties* families = calloc(count, sizeof(*families));
    if (!families) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    isabellGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, families);
    uint32_t family = 0;
    while (family < count && (!families[family].queueCount ||
           !(families[family].queueFlags & ISABELL_QUEUE_GRAPHICS_BIT))) ++family;
    free(families);
    if (family == count) return ISABELL_ERROR_INITIALIZATION_FAILED;

    float priority = 1.0f;
    IsabellDeviceQueueCreateInfo queueInfo = {0};
    queueInfo.sType = ISABELL_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = family;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    IsabellDeviceCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queueInfo;
    IsabellResult result = isabellCreateDevice(physicalDevice, &info, NULL, &device->handle);
    if (result != ISABELL_SUCCESS) {
        device->handle = ISABELL_NULL_HANDLE;
        return result;
    }
    device->graphicsQueueFamily = family;
    isabellGetDeviceQueue(device->handle, family, 0, &device->graphicsQueue);
    return ISABELL_SUCCESS;
}

void isabellDestroyGraphicsDevice(IsabellGraphicsDevice* device) {
    if (device && device->handle != ISABELL_NULL_HANDLE) {
        isabellDeviceWaitIdle(device->handle);
        isabellDestroyDevice(device->handle, NULL);
        device->handle = ISABELL_NULL_HANDLE;
        device->graphicsQueue = ISABELL_NULL_HANDLE;
        device->graphicsQueueFamily = 0;
    }
}

IsabellResult isabellCreateCommands(const IsabellGraphicsDevice* device, IsabellCommands* commands) {
    if (!device || device->handle == ISABELL_NULL_HANDLE || !commands)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    commands->pool = ISABELL_NULL_HANDLE;
    commands->buffer = NULL;
    IsabellCommandPoolCreateInfo poolInfo = {0};
    poolInfo.sType = ISABELL_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = ISABELL_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = device->graphicsQueueFamily;
    IsabellResult result = isabellCreateCommandPool(device->handle, &poolInfo, NULL, &commands->pool);
    if (result != ISABELL_SUCCESS) {
        commands->pool = ISABELL_NULL_HANDLE;
        return result;
    }
    IsabellCommandBufferAllocateInfo alloc = {0};
    alloc.sType = ISABELL_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc.commandPool = commands->pool;
    alloc.level = ISABELL_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    result = isabellAllocateCommandBuffers(device->handle, &alloc, &commands->buffer);
    if (result != ISABELL_SUCCESS) {
        isabellDestroyCommandPool(device->handle, commands->pool, NULL);
        commands->pool = ISABELL_NULL_HANDLE;
        commands->buffer = NULL;
    }
    return result;
}

IsabellResult isabellBeginCommands(const IsabellCommands* commands) {
    if (!commands || !commands->buffer) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellCommandBufferBeginInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    return isabellBeginCommandBuffer(commands->buffer, &info);
}

IsabellResult isabellEndCommands(const IsabellCommands* commands) {
    if (!commands || !commands->buffer) return ISABELL_ERROR_INITIALIZATION_FAILED;
    return isabellEndCommandBuffer(commands->buffer);
}

IsabellResult isabellSubmitCommands(const IsabellGraphicsDevice* device, const IsabellCommands* commands) {
    if (!device || !device->graphicsQueue || !commands || !commands->buffer)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellSubmitInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_SUBMIT_INFO;
    info.commandBufferCount = 1;
    info.pCommandBuffers = &commands->buffer;
    IsabellResult result = isabellQueueSubmit(device->graphicsQueue, 1, &info, ISABELL_NULL_HANDLE);
    if (result != ISABELL_SUCCESS) return result;
    return isabellQueueWaitIdle(device->graphicsQueue);
}

void isabellDestroyCommands(const IsabellGraphicsDevice* device, IsabellCommands* commands) {
    if (device && device->handle != ISABELL_NULL_HANDLE && commands && commands->pool != ISABELL_NULL_HANDLE) {
        isabellDestroyCommandPool(device->handle, commands->pool, NULL);
        commands->pool = ISABELL_NULL_HANDLE;
        commands->buffer = NULL;
    }
}
