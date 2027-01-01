#ifndef ISABELL_CLEAR_H_
#define ISABELL_CLEAR_H_

#include "isabell_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Clear an offscreen RGBA8 image and copy its pixels to caller-owned memory.
   rgbaSize must be at least width * height * 4 bytes. This call blocks. */
IsabellResult isabellClearPixels(IsabellPhysicalDevice physicalDevice,
                                 const IsabellGraphicsDevice* device,
                                 uint32_t width, uint32_t height,
                                 const float color[4], unsigned char* rgba,
                                 size_t rgbaSize);

#ifdef __cplusplus
}
#endif
#endif
