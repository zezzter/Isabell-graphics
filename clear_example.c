#include "isabell_clear.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    IsabellContext context = {0};
    IsabellGraphicsDevice device = {0};
    IsabellPhysicalDevice* adapters = NULL;
    unsigned char* pixels = NULL;
    int status = 1;
    uint32_t count = 0;
    IsabellResult r = isabellCreateContext(&context, "Isabell clear demo");
    if (r != ISABELL_SUCCESS) goto done;
    r = isabellEnumerateAdapters(&context, &count, NULL);
    if (r != ISABELL_SUCCESS || !count) goto done;
    adapters = calloc(count, sizeof(*adapters));
    if (!adapters) goto done;
    r = isabellEnumerateAdapters(&context, &count, adapters);
    if (r != ISABELL_SUCCESS || !count) goto done;
    r = isabellCreateGraphicsDevice(adapters[0], &device);
    if (r != ISABELL_SUCCESS) goto done;
    const uint32_t width = 256, height = 256;
    pixels = malloc((size_t)width * height * 4);
    if (!pixels) goto done;
    const float color[4] = {0.12f, 0.36f, 0.85f, 1.0f};
    r = isabellClearPixels(adapters[0], &device, width, height, color, pixels, (size_t)width * height * 4);
    if (r != ISABELL_SUCCESS) goto done;
    FILE* file = fopen("isabell-clear.ppm", "wb");
    if (!file) goto done;
    int ok = fprintf(file, "P6\n%u %u\n255\n", width, height) > 0;
    for (size_t i = 0; ok && i < (size_t)width * height; ++i)
        ok = fwrite(pixels + i * 4, 1, 3, file) == 3;
    if (fclose(file) != 0) ok = 0;
    if (!ok) goto done;
    puts("Wrote isabell-clear.ppm");
    status = 0;
done:
    if (status) fprintf(stderr, "Clear demo failed (Vulkan result %d)\n", (int)r);
    free(pixels);
    free(adapters);
    isabellDestroyGraphicsDevice(&device);
    isabellDestroyContext(&context);
    return status;
}
