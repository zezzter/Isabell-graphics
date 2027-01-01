#include "isabell_window.h"
#include <SDL.h>
#include <SDL_vulkan.h>
#include <stdlib.h>
#include <string.h>

struct IsabellWindow {
    SDL_Window* window;
    int videoInitialized, closed, recreate, failed;
    IsabellContext context;
    IsabellPhysicalDevice physical;
    IsabellGraphicsDevice device;
    IsabellSurfaceKHR surface;
    IsabellSwapchainKHR swapchain;
    IsabellImage* images;
    IsabellImageView* views;
    IsabellWindowImagesRelease releaseViews;
    void* releaseData;
    IsabellFormat format;
    IsabellExtent2D extent;
    IsabellSemaphore* finished;
    IsabellFence* imageFences;
    uint32_t imageCount;
    IsabellSemaphore acquired[2];
    IsabellFence fence[2];
    IsabellCommands commands[2];
    uint32_t frame;
};

static void drop_swapchain(IsabellWindow* w) {
    IsabellDevice d = w->device.handle;
    if (w->views && w->releaseViews) w->releaseViews(w->releaseData);
    if (w->views) {
        for (uint32_t i = 0; i < w->imageCount; ++i)
            if (w->views[i]) isabellDestroyImageView(d, w->views[i], NULL);
    }
    free(w->views); w->views = NULL;
    if (w->finished) {
        for (uint32_t i = 0; i < w->imageCount; ++i)
            if (w->finished[i]) isabellDestroySemaphore(d, w->finished[i], NULL);
    }
    free(w->imageFences); w->imageFences = NULL;
    free(w->finished); free(w->images);
    w->finished = NULL; w->images = NULL; w->imageCount = 0;
    if (w->swapchain) isabellDestroySwapchainKHR(d, w->swapchain, NULL);
    w->swapchain = ISABELL_NULL_HANDLE;
}

static uint32_t clamp_u32(uint32_t x, uint32_t lo, uint32_t hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

static IsabellResult make_swapchain(IsabellWindow* w) {
    IsabellSurfaceCapabilitiesKHR caps;
    IsabellResult r = isabellGetPhysicalDeviceSurfaceCapabilitiesKHR(w->physical, w->surface, &caps);
    if (r != ISABELL_SUCCESS) return r;
    if (!(caps.supportedUsageFlags & ISABELL_IMAGE_USAGE_TRANSFER_DST_BIT))
        return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    uint32_t n = 0;
    r = isabellGetPhysicalDeviceSurfaceFormatsKHR(w->physical, w->surface, &n, NULL);
    if (r != ISABELL_SUCCESS || !n) return r == ISABELL_SUCCESS ? ISABELL_ERROR_FORMAT_NOT_SUPPORTED : r;
    IsabellSurfaceFormatKHR* formats = calloc(n, sizeof(*formats));
    if (!formats) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    r = isabellGetPhysicalDeviceSurfaceFormatsKHR(w->physical, w->surface, &n, formats);
    if (r != ISABELL_SUCCESS) { free(formats); return r; }
    IsabellSurfaceFormatKHR format = formats[0];
    for (uint32_t i = 0; i < n; ++i)
        if (formats[i].format == ISABELL_FORMAT_B8G8R8A8_UNORM) { format = formats[i]; break; }
    free(formats);
    if (format.format == ISABELL_FORMAT_UNDEFINED) format.format = ISABELL_FORMAT_B8G8R8A8_UNORM;
    IsabellExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        int x, y; SDL_Vulkan_GetDrawableSize(w->window, &x, &y);
        if (x <= 0 || y <= 0) return ISABELL_ERROR_OUT_OF_DATE_KHR;
        extent.width = clamp_u32((uint32_t)x, caps.minImageExtent.width, caps.maxImageExtent.width);
        extent.height = clamp_u32((uint32_t)y, caps.minImageExtent.height, caps.maxImageExtent.height);
    }
    if (!extent.width || !extent.height) return ISABELL_ERROR_OUT_OF_DATE_KHR;
    uint32_t count = caps.minImageCount + 1;
    if (caps.maxImageCount && count > caps.maxImageCount) count = caps.maxImageCount;
    IsabellCompositeAlphaFlagBitsKHR alpha = ISABELL_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & alpha)) {
        uint32_t flags = caps.supportedCompositeAlpha;
        if (!flags) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        alpha = (IsabellCompositeAlphaFlagBitsKHR)(flags & (0u - flags));
    }
    IsabellSwapchainCreateInfoKHR info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = w->surface; info.minImageCount = count;
    info.imageFormat = format.format; info.imageColorSpace = format.colorSpace;
    info.imageExtent = extent; info.imageArrayLayers = 1;
    info.imageUsage = ISABELL_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (caps.supportedUsageFlags & ISABELL_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)
        info.imageUsage |= ISABELL_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform; info.compositeAlpha = alpha;
    info.presentMode = ISABELL_PRESENT_MODE_FIFO_KHR; info.clipped = ISABELL_TRUE;
    r = isabellCreateSwapchainKHR(w->device.handle, &info, NULL, &w->swapchain);
    if (r != ISABELL_SUCCESS) { w->swapchain = ISABELL_NULL_HANDLE; return r; }
    r = isabellGetSwapchainImagesKHR(w->device.handle, w->swapchain, &w->imageCount, NULL);
    if (r != ISABELL_SUCCESS || !w->imageCount) return r == ISABELL_SUCCESS ? ISABELL_ERROR_INITIALIZATION_FAILED : r;
    w->format = format.format; w->extent = extent;
    w->images = calloc(w->imageCount, sizeof(*w->images));
    w->finished = calloc(w->imageCount, sizeof(*w->finished));
    w->imageFences = calloc(w->imageCount, sizeof(*w->imageFences));
    if (!w->images || !w->finished || !w->imageFences) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    r = isabellGetSwapchainImagesKHR(w->device.handle, w->swapchain, &w->imageCount, w->images);
    if (r != ISABELL_SUCCESS) return r;
    if (info.imageUsage & ISABELL_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) {
        w->views = calloc(w->imageCount, sizeof(*w->views));
        if (!w->views) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
        for (uint32_t i = 0; i < w->imageCount; ++i) {
            IsabellImageViewCreateInfo view = {0};
            view.sType = ISABELL_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            view.image = w->images[i]; view.viewType = ISABELL_IMAGE_VIEW_TYPE_2D;
            view.format = format.format;
            view.subresourceRange.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
            view.subresourceRange.levelCount =  1; view.subresourceRange.layerCount = 1;
            r = isabellCreateImageView(w->device.handle, &view, NULL, &w->views[i]);
            if (r != ISABELL_SUCCESS) { w->views[i] = ISABELL_NULL_HANDLE; return r; }
        }
    }
    IsabellSemaphoreCreateInfo sem = {0};
    sem.sType = ISABELL_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (uint32_t i = 0; i < w->imageCount; ++i) {
        r = isabellCreateSemaphore(w->device.handle, &sem, NULL, &w->finished[i]);
        if (r != ISABELL_SUCCESS) { w->finished[i] = ISABELL_NULL_HANDLE; return r; }
    }
    return ISABELL_SUCCESS;
}

static IsabellResult make_device(IsabellWindow* w) {
    uint32_t count = 0;
    IsabellResult r = isabellEnumeratePhysicalDevices(w->context.instance, &count, NULL);
    if (r != ISABELL_SUCCESS || !count) return r == ISABELL_SUCCESS ? ISABELL_ERROR_INITIALIZATION_FAILED : r;
    IsabellPhysicalDevice* devices = calloc(count, sizeof(*devices));
    if (!devices) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    r = isabellEnumeratePhysicalDevices(w->context.instance, &count, devices);
    if (r != ISABELL_SUCCESS) { free(devices); return r; }
    uint32_t family = UINT32_MAX;
    for (uint32_t i = 0; i < count && family == UINT32_MAX; ++i) {
        uint32_t nq = 0;
        isabellGetPhysicalDeviceQueueFamilyProperties(devices[i], &nq, NULL);
        IsabellQueueFamilyProperties* q = calloc(nq, sizeof(*q));
        if (!q) continue;
        isabellGetPhysicalDeviceQueueFamilyProperties(devices[i], &nq, q);
        for (uint32_t j = 0; j < nq; ++j) {
            IsabellBool32 present = ISABELL_FALSE;
            r = isabellGetPhysicalDeviceSurfaceSupportKHR(devices[i], j, w->surface, &present);
            if (r == ISABELL_SUCCESS && present && q[j].queueCount && (q[j].queueFlags & ISABELL_QUEUE_GRAPHICS_BIT)) {
                family = j; w->physical = devices[i]; break;
            }
        }
        free(q);
    }
    free(devices);
    if (family == UINT32_MAX) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    float priority = 1.0f;
    IsabellDeviceQueueCreateInfo qi = {0};
    qi.sType = ISABELL_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qi.queueFamilyIndex = family; qi.queueCount = 1; qi.pQueuePriorities = &priority;
    const char* extension = ISABELL_KHR_SWAPCHAIN_EXTENSION_NAME;
    IsabellDeviceCreateInfo di = {0};
    di.sType = ISABELL_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi;
    di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &extension;
    r = isabellCreateDevice(w->physical, &di, NULL, &w->device.handle);
    if (r != ISABELL_SUCCESS) { w->device.handle = ISABELL_NULL_HANDLE; return r; }
    w->device.graphicsQueueFamily = family;
    isabellGetDeviceQueue(w->device.handle, family, 0, &w->device.graphicsQueue);
    return ISABELL_SUCCESS;
}

void isabellDestroyWindow(IsabellWindow* w) {
    if (!w) return;
    if (w->device.handle) {
        isabellDeviceWaitIdle(w->device.handle);
        drop_swapchain(w);
        for (uint32_t i = 0; i < 2; ++i) {
            isabellDestroyCommands(&w->device, &w->commands[i]);
            if (w->fence[i]) isabellDestroyFence(w->device.handle, w->fence[i], NULL);
            if (w->acquired[i]) isabellDestroySemaphore(w->device.handle, w->acquired[i], NULL);
        }
        isabellDestroyGraphicsDevice(&w->device);
    }
    if (w->surface) isabellDestroySurfaceKHR(w->context.instance, w->surface, NULL);
    isabellDestroyContext(&w->context);
    if (w->window) SDL_DestroyWindow(w->window);
    if (w->videoInitialized) SDL_QuitSubSystem(SDL_INIT_VIDEO);
    free(w);
}

IsabellResult isabellCreateWindow(const char* title, uint32_t width, uint32_t height, IsabellWindow** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out = NULL;
    if (!width || !height || width > 2147483647u || height > 2147483647u) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellWindow* w = calloc(1, sizeof(*w));
    if (!w) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    IsabellResult r = ISABELL_ERROR_INITIALIZATION_FAILED;
    const char** extensions = NULL;
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) goto fail;
    w->videoInitialized = 1;
    w->window = SDL_CreateWindow(title ? title : "Isabell", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        (int)width, (int)height, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (!w->window) goto fail;
    unsigned count = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(w->window, &count, NULL) || !count) goto fail;
    extensions = calloc(count, sizeof(*extensions));
    if (!extensions) { r = ISABELL_ERROR_OUT_OF_HOST_MEMORY; goto fail; }
    if (!SDL_Vulkan_GetInstanceExtensions(w->window, &count, extensions)) goto fail;
    IsabellApplicationInfo app = {0};
    app.sType = ISABELL_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = title ? title : "Isabell"; app.apiVersion = ISABELL_API_VERSION_1_0;
    IsabellInstanceCreateInfo ci = {0};
    ci.sType = ISABELL_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = count; ci.ppEnabledExtensionNames = extensions;
    r = isabellCreateInstance(&ci, NULL, &w->context.instance);
    free(extensions); extensions = NULL;
    if (r != ISABELL_SUCCESS) { w->context.instance = ISABELL_NULL_HANDLE; goto fail; }
    SDL_vulkanSurface surface;
    if (!SDL_Vulkan_CreateSurface(w->window, (SDL_vulkanInstance)w->context.instance, &surface)) {
        r = ISABELL_ERROR_INITIALIZATION_FAILED; goto fail;
    }
    w->surface = (IsabellSurfaceKHR)surface;
    r = make_device(w);
    if (r != ISABELL_SUCCESS) goto fail;
    r = make_swapchain(w);
    if (r != ISABELL_SUCCESS) goto fail;
    IsabellSemaphoreCreateInfo sem = {0}; sem.sType = ISABELL_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    IsabellFenceCreateInfo fence = {0};
    fence.sType = ISABELL_STRUCTURE_TYPE_FENCE_CREATE_INFO; fence.flags = ISABELL_FENCE_CREATE_SIGNALED_BIT;
    for (uint32_t i = 0; i < 2; ++i) {
        r = isabellCreateSemaphore(w->device.handle, &sem, NULL, &w->acquired[i]);
        if (r != ISABELL_SUCCESS) { w->acquired[i] = ISABELL_NULL_HANDLE; goto fail; }
        r = isabellCreateFence(w->device.handle, &fence, NULL, &w->fence[i]);
        if (r != ISABELL_SUCCESS) { w->fence[i] = ISABELL_NULL_HANDLE; goto fail; }
        r = isabellCreateCommands(&w->device, &w->commands[i]);
        if (r != ISABELL_SUCCESS) goto fail;
    }
    *out = w; return ISABELL_SUCCESS;
fail:
    free(extensions); isabellDestroyWindow(w); return r;
}

IsabellResult isabellGetWindowImages(const IsabellWindow* w, IsabellWindowImages* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!w || !w->views || w->failed) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    out->device = &w->device; out->physical = w->physical; out->views = w->views; out->count = w->imageCount;
    out->format = w->format; out->extent = w->extent;
    return ISABELL_SUCCESS;
}

void isabellSetWindowImagesRelease(IsabellWindow* w, IsabellWindowImagesRelease release, void* userData) {
    if (!w) return;
    w->releaseViews = release; w->releaseData = userData;
}

void isabellSetWindowTitle(IsabellWindow* w, const char* title) {
    if (w && title) SDL_SetWindowTitle(w->window, title);
}

static void handle_window_event(IsabellWindow* w,const SDL_Event* e) {
    if (e->type == SDL_QUIT) w->closed = 1;
    if (e->type == SDL_WINDOWEVENT && e->window.windowID == SDL_GetWindowID(w->window)) {
        if (e->window.event == SDL_WINDOWEVENT_CLOSE) w->closed = 1;
        if (e->window.event == SDL_WINDOWEVENT_SIZE_CHANGED) w->recreate = 1;
    }
}
int isabellPollWindow(IsabellWindow* w) {
    if (!w) return 0;
    SDL_Event e;
    while (SDL_PollEvent(&e)) handle_window_event(w,&e);
    return !w->closed;
}
int isabellWaitWindowEvents(IsabellWindow* w,int timeoutMs) {
    if (!w || w->closed) return 0;
    SDL_Event e;
    if (SDL_WaitEventTimeout(&e,timeoutMs<0?-1:timeoutMs)) handle_window_event(w,&e);
    return isabellPollWindow(w);
}

static IsabellResult present_frame(IsabellWindow* w, const float color[4], IsabellWindowRecord record, void* data,int poll) {
    if (!w || (!color && !record) || w->failed) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDevice d = w->device.handle;
    if (w->recreate) {
        if (poll) return ISABELL_ERROR_OUT_OF_DATE_KHR;
        int x, y; SDL_Vulkan_GetDrawableSize(w->window, &x, &y);
        if (x <= 0 || y <= 0) return ISABELL_ERROR_OUT_OF_DATE_KHR;
        IsabellResult r = isabellDeviceWaitIdle(d);
        if (r != ISABELL_SUCCESS) return r;
        drop_swapchain(w);
        r = make_swapchain(w);
        if (r != ISABELL_SUCCESS) { drop_swapchain(w); return r; }
        w->recreate = 0;
    }
    uint32_t frame = w->frame;
    IsabellCommands* commands = &w->commands[frame];
    IsabellResult r = isabellWaitForFences(d, 1, &w->fence[frame], ISABELL_TRUE, poll?0:UINT64_MAX);
    if (poll && r==ISABELL_TIMEOUT) return ISABELL_NOT_READY;
    if (r != ISABELL_SUCCESS) return r;
    /* Check all image fences before acquiring. An acquired image cannot
       simply be abandoned when its previous work is still pending. */
    if (poll) for (uint32_t i=0;i<w->imageCount;i++) {
        if (!w->imageFences[i]) continue;
        r=isabellWaitForFences(d,1,&w->imageFences[i],ISABELL_TRUE,0);
        if (r==ISABELL_TIMEOUT) return ISABELL_NOT_READY;
        if (r!=ISABELL_SUCCESS) return r;
    }
    uint32_t index = 0;
    r = isabellAcquireNextImageKHR(d, w->swapchain, poll?0:UINT64_MAX, w->acquired[frame], ISABELL_NULL_HANDLE, &index);
    if (poll && r==ISABELL_TIMEOUT) return ISABELL_NOT_READY;
    if (r == ISABELL_ERROR_OUT_OF_DATE_KHR) { w->recreate = 1; return r; }
    if (r != ISABELL_SUCCESS && r != ISABELL_SUBOPTIMAL_KHR) return r;
    if (r == ISABELL_SUBOPTIMAL_KHR) w->recreate = 1;
    /* Permit CPU updates to resources associated with this acquired image. */
    if (w->imageFences[index] && w->imageFences[index] != w->fence[frame]) {
        r = isabellWaitForFences(d, 1, &w->imageFences[index], ISABELL_TRUE, UINT64_MAX);
        if (r != ISABELL_SUCCESS) goto failed;
    }
    /* The pool permits reset. The previous submission has completed. */
    r = isabellResetCommandBuffer(commands->buffer, 0);
    if (r != ISABELL_SUCCESS) goto failed;
    r = isabellBeginCommands(commands);
    if (r != ISABELL_SUCCESS) goto failed;
    if (record) {
        r = record(commands->buffer, index, data);
        if (r != ISABELL_SUCCESS) goto failed;
    } else {
        IsabellImageSubresourceRange range = {0};
        range.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT; range.levelCount = 1; range.layerCount = 1;
        IsabellImageMemoryBarrier b = {0};
        b.sType = ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        b.oldLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED; b.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.dstAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
        b.image = w->images[index]; b.subresourceRange = range;
        isabellCmdPipelineBarrier(commands->buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
            ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
        IsabellClearColorValue clear; memcpy(clear.float32, color, sizeof(clear.float32));
        isabellCmdClearColorImage(commands->buffer, w->images[index], ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1, &range);
        b.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        b.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = 0;
        isabellCmdPipelineBarrier(commands->buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
            ISABELL_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    }
    r = isabellEndCommands(commands);
    if (r != ISABELL_SUCCESS) goto failed;
    r = isabellResetFences(d, 1, &w->fence[frame]);
    if (r != ISABELL_SUCCESS) goto failed;
    IsabellPipelineStageFlags stage = record ? ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT : ISABELL_PIPELINE_STAGE_TRANSFER_BIT;
    IsabellSubmitInfo submit = {0};
    submit.sType = ISABELL_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1; submit.pWaitSemaphores = &w->acquired[frame]; submit.pWaitDstStageMask = &stage;
    submit.commandBufferCount = 1; submit.pCommandBuffers = &commands->buffer;
    submit.signalSemaphoreCount = 1; submit.pSignalSemaphores = &w->finished[index];
    r = isabellQueueSubmit(w->device.graphicsQueue, 1, &submit, w->fence[frame]);
    if (r != ISABELL_SUCCESS) goto failed;
    w->imageFences[index] = w->fence[frame];
    IsabellPresentInfoKHR present = {0};
    present.sType = ISABELL_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1; present.pWaitSemaphores = &w->finished[index];
    present.swapchainCount = 1; present.pSwapchains = &w->swapchain; present.pImageIndices = &index;
    w->frame = (frame + 1) % 2;
    r = isabellQueuePresentKHR(w->device.graphicsQueue, &present);
    if (r == ISABELL_ERROR_OUT_OF_DATE_KHR || r == ISABELL_SUBOPTIMAL_KHR) { w->recreate = 1; return r; }
    if (r != ISABELL_SUCCESS) goto failed;
    return ISABELL_SUCCESS;
failed:
    w->failed = 1;
    return r;
}

IsabellResult isabellPresentClear(IsabellWindow* w, const float color[4]) {
    return present_frame(w, color, NULL, NULL,0);
}
IsabellResult isabellPresentRecorded(IsabellWindow* w, IsabellWindowRecord record, void* data) {
    return present_frame(w, NULL, record, data,0);
}

IsabellResult isabellTryPresentRecorded(IsabellWindow* w,IsabellWindowRecord record,void* data) {
    return present_frame(w,NULL,record,data,1);
}
