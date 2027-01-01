#include "isabell_runtime.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    IsabellContext context = {0};
    IsabellResult result = isabellCreateContext(&context, "Isabell adapter demo");
    if (result != ISABELL_SUCCESS) {
        fprintf(stderr, "Context creation failed: %d\n", (int)result);
        return 1;
    }
    uint32_t count = 0;
    result = isabellEnumerateAdapters(&context, &count, NULL);
    if (result != ISABELL_SUCCESS || count == 0) {
        fprintf(stderr, "No adapters available or enumeration failed: %d\n", (int)result);
        isabellDestroyContext(&context);
        return 1;
    }
    IsabellPhysicalDevice* adapters = calloc(count, sizeof(*adapters));
    if (!adapters) {
        isabellDestroyContext(&context);
        return 1;
    }
    result = isabellEnumerateAdapters(&context, &count, adapters);
    if (result == ISABELL_SUCCESS) {
        for (uint32_t i = 0; i < count; ++i) {
            IsabellPhysicalDeviceProperties properties;
            isabellGetPhysicalDeviceProperties(adapters[i], &properties);
            printf("Adapter %u: %s\n", (unsigned)i, properties.deviceName);
        }
        IsabellGraphicsDevice device = {0};
        result = isabellCreateGraphicsDevice(adapters[0], &device);
        if (result == ISABELL_SUCCESS) {
            printf("Graphics device ready (queue family %u)\n", (unsigned)device.graphicsQueueFamily);
            IsabellCommands commands = {0};
            result = isabellCreateCommands(&device, &commands);
            if (result == ISABELL_SUCCESS) result = isabellBeginCommands(&commands);
            if (result == ISABELL_SUCCESS) result = isabellEndCommands(&commands);
            if (result == ISABELL_SUCCESS) result = isabellSubmitCommands(&device, &commands);
            if (result == ISABELL_SUCCESS) puts("Command buffer submitted successfully");
            else fprintf(stderr, "Command submission failed: %d\n", (int)result);
            isabellDestroyCommands(&device, &commands);
            isabellDestroyGraphicsDevice(&device);
        } else {
            fprintf(stderr, "Graphics device creation failed: %d\n", (int)result);
        }
    } else {
        fprintf(stderr, "Adapter enumeration failed: %d\n", (int)result);
    }
    free(adapters);
    isabellDestroyContext(&context);
    return result == ISABELL_SUCCESS ? 0 : 1;
}
