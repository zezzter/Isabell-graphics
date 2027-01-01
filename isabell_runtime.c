#include "isabell_runtime.h"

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
