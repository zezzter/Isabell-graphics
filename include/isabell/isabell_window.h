#ifndef ISABELL_WINDOW_H_
#define ISABELL_WINDOW_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional SDL2 window integration. Window calls must run on the main thread. */
typedef struct IsabellWindow IsabellWindow;
IsabellResult isabellCreateWindow(const char* title, uint32_t width, uint32_t height, IsabellWindow** out);
/* Borrowed handles for building color framebuffers. Views become invalid on
   swapchain recreation or window destruction. Release framebuffers first. */
typedef struct IsabellWindowImages {
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    const IsabellImageView* views;
    uint32_t count;
    IsabellFormat format;
    IsabellExtent2D extent;
} IsabellWindowImages;
IsabellResult isabellGetWindowImages(const IsabellWindow* window, IsabellWindowImages* out);
/* Called on the main thread after GPU idle, before views are destroyed.
   Release dependent framebuffers here. Do not call window functions in the callback. */
typedef void (*IsabellWindowImagesRelease)(void* userData);
void isabellSetWindowImagesRelease(IsabellWindow* window, IsabellWindowImagesRelease release, void* userData);
/* Set the native window title on the main thread. */
void isabellSetWindowTitle(IsabellWindow* window, const char* title);
/* Returns zero when the window should close. */
int isabellPollWindow(IsabellWindow* window);
/* Sleep until an SDL event or timeout. Use when the scene is unchanged.
   timeoutMs=-1 waits indefinitely. Returns zero when the window closes. */
int isabellWaitWindowEvents(IsabellWindow* window,int timeoutMs);
/* Previous rendering for the acquired image has completed before the callback.
   Per-image CPU-written resources may be updated here. Record into a begun
   command buffer for the acquired image. The callback
   must leave the image in PRESENT_SRC_KHR and must not retain the command. */
typedef IsabellResult (*IsabellWindowRecord)(IsabellCommandBuffer command, uint32_t imageIndex, void* userData);
IsabellResult isabellPresentRecorded(IsabellWindow* window, IsabellWindowRecord record, void* userData);
/* Poll frame readiness before acquiring an image. Returns NOT_READY when
   busy. Swapchain recreation still requires isabellPresentRecorded. Queue
   presentation itself may block in the platform compositor. */
IsabellResult isabellTryPresentRecorded(IsabellWindow* window,IsabellWindowRecord record,void* userData);
/* Clears and presents one frame. Recreates the swapchain when necessary. */
IsabellResult isabellPresentClear(IsabellWindow* window, const float color[4]);
void isabellDestroyWindow(IsabellWindow* window);
#ifdef __cplusplus
}
#endif
#endif
