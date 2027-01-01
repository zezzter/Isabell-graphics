#include "isabell_clear.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double milliseconds(void) {
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1000000.0;
}

int main(void) {
    enum { width = 256, height = 256, iterations = 50, bytes = width * height * 4 };
    IsabellContext context = {0};
    IsabellGraphicsDevice device = {0};
    IsabellClearSession* session = NULL;
    IsabellPhysicalDevice* adapters = NULL;
    unsigned char* reference = malloc(bytes);
    unsigned char* pixels = malloc(bytes);
    uint32_t count = 0;
    int status = 1;
    const float color[4] = {0.12f, 0.36f, 0.85f, 1.0f};
    if (!reference || !pixels) goto done;
    if (isabellCreateContext(&context, "Isabell clear benchmark") != ISABELL_SUCCESS) goto done;
    if (isabellEnumerateAdapters(&context, &count, NULL) != ISABELL_SUCCESS || !count) goto done;
    adapters = calloc(count, sizeof(*adapters));
    if (!adapters) goto done;
    if (isabellEnumerateAdapters(&context, &count, adapters) != ISABELL_SUCCESS || !count) goto done;
    if (isabellCreateGraphicsDevice(adapters[0], &device) != ISABELL_SUCCESS) goto done;

    /* Warm up the driver before measuring either path. */
    if (isabellClearPixels(adapters[0], &device, width, height, color, reference, bytes) != ISABELL_SUCCESS) goto done;
    double start = milliseconds();
    for (int i = 0; i < iterations; ++i)
        if (isabellClearPixels(adapters[0], &device, width, height, color, reference, bytes) != ISABELL_SUCCESS) goto done;
    double baseline = milliseconds() - start;
    start = milliseconds();
    if (isabellCreateClearSession(adapters[0], &device, width, height, color, &session) != ISABELL_SUCCESS) goto done;
    double setup = milliseconds() - start;
    if (isabellReadClearSession(session, pixels, bytes) != ISABELL_SUCCESS || memcmp(reference, pixels, bytes)) goto done;
    start = milliseconds();
    for (int i = 0; i < iterations; ++i)
        if (isabellReadClearSession(session, pixels, bytes) != ISABELL_SUCCESS) goto done;
    double reuse = milliseconds() - start;
    if (memcmp(reference, pixels, bytes)) goto done;
    printf("%d clears, %dx%d RGBA8, blocking readback\n", iterations, width, height);
    printf("One-shot: %.3f ms\nSession setup: %.3f ms\nReused: %.3f ms\n", baseline, setup, reuse);
    if (reuse > 0.0) printf("Repeated-call speedup: %.2fx (setup excluded)\n", baseline / reuse);
    status = 0;
done:
    if (status) fputs("Benchmark failed or pixel results differed.\n", stderr);
    isabellDestroyClearSession(session);
    isabellDestroyGraphicsDevice(&device);
    isabellDestroyContext(&context);
    free(adapters); free(reference); free(pixels);
    return status;
}
