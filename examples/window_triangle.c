#include "isabell_window.h"
#include "isabell_pipeline.h"
#include "isabell_resources.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct Triangle {
    const IsabellGraphicsDevice* device;
    IsabellShaderModule vertex, fragment;
    IsabellGraphicsPipeline pipeline;
    IsabellFramebuffer* frames;
    uint32_t count;
    IsabellWindow* window;
} Triangle;

static void release_frames(void* data) {
    Triangle* t = data;
    for (uint32_t i = 0; i < t->count; ++i) isabellDestroyColorFramebuffer(t->device, t->frames[i]);
    free(t->frames); t->frames = NULL; t->count = 0;
    isabellDestroyGraphicsPipelineResource(t->device, &t->pipeline);
}

static IsabellResult record_triangle(IsabellCommandBuffer cmd, uint32_t index, void* data) {
    Triangle* t = data;
    IsabellWindowImages images;
    IsabellResult r = isabellGetWindowImages(t->window, &images);
    if (r != ISABELL_SUCCESS || index >= images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!t->frames) {
        IsabellGraphicsPipelineDesc desc = {0};
        desc.vertexShader = t->vertex; desc.fragmentShader = t->fragment;
        desc.colorFormat = images.format; desc.finalLayout = ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        r = isabellCreateGraphicsPipelineResource(t->device, &desc, &t->pipeline);
        if (r != ISABELL_SUCCESS) return r;
        t->frames = calloc(images.count, sizeof(*t->frames));
        if (!t->frames) { release_frames(t); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        t->count = images.count;
        for (uint32_t i = 0; i < t->count; ++i) {
            r = isabellCreateColorFramebuffer(t->device, &t->pipeline, images.views[i],
                images.extent.width, images.extent.height, &t->frames[i]);
            if (r != ISABELL_SUCCESS) { release_frames(t); return r; }
        }
    }
    const float clear[4] = {0.04f, 0.05f, 0.09f, 1.0f};
    isabellCmdBeginColorPass(cmd, &t->pipeline, t->frames[index], images.extent.width, images.extent.height, clear);
    isabellCmdDrawVertices(cmd, &t->pipeline, 3, 1);
    isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
}

static IsabellResult load_shader(const IsabellGraphicsDevice* device, const char* path, IsabellShaderModule* out) {
    FILE* f = fopen(path, "rb");
    if (!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (fseek(f, 0, SEEK_END) || ftell(f) < 0) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long length = ftell(f);
    if (fseek(f, 0, SEEK_SET) || length < 20 || length % 4) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* words = malloc((size_t)length);
    if (!words) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t read = fread(words, 1, (size_t)length, f);
    fclose(f);
    IsabellResult r = read == (size_t)length ? isabellLoadShaderSpirv(device, words, read, out) : ISABELL_ERROR_INITIALIZATION_FAILED;
    free(words);
    return r;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "Usage: %s vertex.spv fragment.spv\n", argv[0]); return 1; }
    Triangle t = {0};
    IsabellResult r = isabellCreateWindow("Isabell triangle", 800, 600, &t.window);
    if (r != ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r = isabellGetWindowImages(t.window, &images);
    if (r == ISABELL_SUCCESS) {
        t.device = images.device;
        r = load_shader(t.device, argv[1], &t.vertex);
    }
    if (r == ISABELL_SUCCESS) r = load_shader(t.device, argv[2], &t.fragment);
    isabellSetWindowImagesRelease(t.window, release_frames, &t);
    if (r == ISABELL_SUCCESS) {
        while (isabellPollWindow(t.window)) {
            r = isabellPresentRecorded(t.window, record_triangle, &t);
            if (r == ISABELL_ERROR_OUT_OF_DATE_KHR || r == ISABELL_SUBOPTIMAL_KHR) continue;
            if (r != ISABELL_SUCCESS) break;
        }
    }
    if (t.device) {
        isabellDeviceWaitIdle(t.device->handle);
        isabellReleaseShader(t.device, t.vertex);
        isabellReleaseShader(t.device, t.fragment);
    }
    isabellDestroyWindow(t.window);
    if (r != ISABELL_SUCCESS) fprintf(stderr, "Triangle failed: %d\n", (int)r);
    return r == ISABELL_SUCCESS ? 0 : 1;
}
