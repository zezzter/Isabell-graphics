#ifndef ISABELL_WINDOW_H_
#define ISABELL_WINDOW_H_
#include "isabell_runtime.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional SDL2 window integration. Window calls must run on the main thread. */
typedef struct IsabellWindow IsabellWindow;
IsabellResult isabellCreateWindow(const char* title, uint32_t width, uint32_t height, IsabellWindow** out);
/* Returns zero when the window should close. */
int isabellPollWindow(IsabellWindow* window);
/* Clears and presents one frame. Recreates the swapchain when necessary. */
IsabellResult isabellPresentClear(IsabellWindow* window, const float color[4]);
void isabellDestroyWindow(IsabellWindow* window);
#ifdef __cplusplus
}
#endif
#endif
