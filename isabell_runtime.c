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
