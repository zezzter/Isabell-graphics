#include "isabell_clear.h"
#include <stdint.h>
#include <string.h>

static uint32_t find_memory(IsabellPhysicalDevice physical, uint32_t bits,
                            IsabellMemoryPropertyFlags required) {
    IsabellPhysicalDeviceMemoryProperties props;
    isabellGetPhysicalDeviceMemoryProperties(physical, &props);
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (props.memoryTypes[i].propertyFlags & required) == required)
            return i;
    return UINT32_MAX;
}

static IsabellResult allocate_memory(IsabellPhysicalDevice physical, IsabellDevice device,
                                     const IsabellMemoryRequirements* req,
                                     IsabellMemoryPropertyFlags flags, IsabellDeviceMemory* memory) {
    uint32_t type = find_memory(physical, req->memoryTypeBits, flags);
    if (type == UINT32_MAX) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellMemoryAllocateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    info.allocationSize = req->size;
    info.memoryTypeIndex = type;
    return isabellAllocateMemory(device, &info, NULL, memory);
}

IsabellResult isabellClearPixels(IsabellPhysicalDevice physical,
                                 const IsabellGraphicsDevice* device,
                                 uint32_t width, uint32_t height,
                                 const float color[4], unsigned char* rgba, size_t rgbaSize) {
    if (!physical || !device || !device->handle || !width || !height || !color || !rgba ||
        (size_t)width > SIZE_MAX / 4 / height) return ISABELL_ERROR_INITIALIZATION_FAILED;
    size_t bytes = (size_t)width * height * 4;
    if (rgbaSize < bytes) return ISABELL_ERROR_INITIALIZATION_FAILED;

    IsabellDevice d = device->handle;
    IsabellImage image = ISABELL_NULL_HANDLE;
    IsabellBuffer buffer = ISABELL_NULL_HANDLE;
    IsabellDeviceMemory imageMemory = ISABELL_NULL_HANDLE, bufferMemory = ISABELL_NULL_HANDLE;
    IsabellCommands commands = {0};
    IsabellResult result;
    IsabellMemoryRequirements req;

    IsabellImageCreateInfo imageInfo = {0};
    imageInfo.sType = ISABELL_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = ISABELL_IMAGE_TYPE_2D;
    imageInfo.format = ISABELL_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = ISABELL_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = ISABELL_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = ISABELL_IMAGE_USAGE_TRANSFER_DST_BIT | ISABELL_IMAGE_USAGE_TRANSFER_SRC_BIT;
    imageInfo.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    result = isabellCreateImage(d, &imageInfo, NULL, &image);
    if (result != ISABELL_SUCCESS) { image = ISABELL_NULL_HANDLE; goto cleanup; }
    isabellGetImageMemoryRequirements(d, image, &req);
    result = allocate_memory(physical, d, &req, 0, &imageMemory);
    if (result != ISABELL_SUCCESS) { imageMemory = ISABELL_NULL_HANDLE; goto cleanup; }
    result = isabellBindImageMemory(d, image, imageMemory, 0);
    if (result != ISABELL_SUCCESS) goto cleanup;

    IsabellBufferCreateInfo bufferInfo = {0};
    bufferInfo.sType = ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = bytes;
    bufferInfo.usage = ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT;
    bufferInfo.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    result = isabellCreateBuffer(d, &bufferInfo, NULL, &buffer);
    if (result != ISABELL_SUCCESS) { buffer = ISABELL_NULL_HANDLE; goto cleanup; }
    isabellGetBufferMemoryRequirements(d, buffer, &req);
    result = allocate_memory(physical, d, &req,
        ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT, &bufferMemory);
    if (result != ISABELL_SUCCESS) { bufferMemory = ISABELL_NULL_HANDLE; goto cleanup; }
    result = isabellBindBufferMemory(d, buffer, bufferMemory, 0);
    if (result != ISABELL_SUCCESS) goto cleanup;
    result = isabellCreateCommands(device, &commands);
    if (result != ISABELL_SUCCESS) goto cleanup;
    result = isabellBeginCommands(&commands);
    if (result != ISABELL_SUCCESS) goto cleanup;

    IsabellImageSubresourceRange range = {0};
    range.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1;
    range.layerCount = 1;
    IsabellImageMemoryBarrier barrier = {0};
    barrier.sType = ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.dstAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.srcQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = range;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    IsabellClearColorValue clear;
    memcpy(clear.float32, color, sizeof(clear.float32));
    isabellCmdClearColorImage(commands.buffer, image, ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                             &clear, 1, &range);
    barrier.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = ISABELL_ACCESS_TRANSFER_READ_BIT;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    IsabellBufferImageCopy copy = {0};
    copy.imageSubresource.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = width;
    copy.imageExtent.height = height;
    copy.imageExtent.depth = 1;
    isabellCmdCopyImageToBuffer(commands.buffer, image, ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                buffer, 1, &copy);
    IsabellBufferMemoryBarrier host = {0};
    host.sType = ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    host.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    host.dstAccessMask = ISABELL_ACCESS_HOST_READ_BIT;
    host.srcQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    host.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    host.buffer = buffer;
    host.size = ISABELL_WHOLE_SIZE;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 1, &host, 0, NULL);
    result = isabellEndCommands(&commands);
    if (result != ISABELL_SUCCESS) goto cleanup;
    result = isabellSubmitCommands(device, &commands);
    if (result != ISABELL_SUCCESS) goto cleanup;
    void* mapped = NULL;
    result = isabellMapMemory(d, bufferMemory, 0, bytes, 0, &mapped);
    if (result == ISABELL_SUCCESS) {
        memcpy(rgba, mapped, bytes);
        isabellUnmapMemory(d, bufferMemory);
    }

cleanup:
    isabellDestroyCommands(device, &commands);
    if (buffer) isabellDestroyBuffer(d, buffer, NULL);
    if (bufferMemory) isabellFreeMemory(d, bufferMemory, NULL);
    if (image) isabellDestroyImage(d, image, NULL);
    if (imageMemory) isabellFreeMemory(d, imageMemory, NULL);
    return result;
}

#include <stdlib.h>

struct IsabellClearSession {
    IsabellGraphicsDevice device;
    IsabellImage image;
    IsabellBuffer buffer;
    IsabellDeviceMemory imageMemory, bufferMemory;
    IsabellCommands commands;
    void* mapped;
    size_t bytes;
};

void isabellDestroyClearSession(IsabellClearSession* s) {
    if (!s) return;
    IsabellDevice d = s->device.handle;
    if (s->mapped) isabellUnmapMemory(d, s->bufferMemory);
    isabellDestroyCommands(&s->device, &s->commands);
    if (s->buffer) isabellDestroyBuffer(d, s->buffer, NULL);
    if (s->bufferMemory) isabellFreeMemory(d, s->bufferMemory, NULL);
    if (s->image) isabellDestroyImage(d, s->image, NULL);
    if (s->imageMemory) isabellFreeMemory(d, s->imageMemory, NULL);
    free(s);
}

IsabellResult isabellCreateClearSession(IsabellPhysicalDevice physical,
    const IsabellGraphicsDevice* device, uint32_t width, uint32_t height,
    const float color[4], IsabellClearSession** output) {
    if (!output) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *output = NULL;
    if (!physical || !device || !device->handle || !width || !height || !color ||
        (size_t)width > SIZE_MAX / 4 / height) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellClearSession* s = calloc(1, sizeof(*s));
    if (!s) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    s->device = *device;
    s->bytes = (size_t)width * height * 4;
    IsabellDevice d = device->handle;
    IsabellResult r;
    IsabellMemoryRequirements req;
    IsabellImageCreateInfo im = {0};
    im.sType = ISABELL_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    im.imageType = ISABELL_IMAGE_TYPE_2D;
    im.format = ISABELL_FORMAT_R8G8B8A8_UNORM;
    im.extent.width = width; im.extent.height = height; im.extent.depth = 1;
    im.mipLevels = 1; im.arrayLayers = 1; im.samples = ISABELL_SAMPLE_COUNT_1_BIT;
    im.tiling = ISABELL_IMAGE_TILING_OPTIMAL;
    im.usage = ISABELL_IMAGE_USAGE_TRANSFER_DST_BIT | ISABELL_IMAGE_USAGE_TRANSFER_SRC_BIT;
    im.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    im.initialLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    r = isabellCreateImage(d, &im, NULL, &s->image);
    if (r != ISABELL_SUCCESS) { s->image = ISABELL_NULL_HANDLE; goto fail; }
    isabellGetImageMemoryRequirements(d, s->image, &req);
    r = allocate_memory(physical, d, &req, 0, &s->imageMemory);
    if (r != ISABELL_SUCCESS) { s->imageMemory = ISABELL_NULL_HANDLE; goto fail; }
    r = isabellBindImageMemory(d, s->image, s->imageMemory, 0);
    if (r != ISABELL_SUCCESS) goto fail;
    IsabellBufferCreateInfo bi = {0};
    bi.sType = ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size = s->bytes; bi.usage = ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT;
    bi.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    r = isabellCreateBuffer(d, &bi, NULL, &s->buffer);
    if (r != ISABELL_SUCCESS) { s->buffer = ISABELL_NULL_HANDLE; goto fail; }
    isabellGetBufferMemoryRequirements(d, s->buffer, &req);
    r = allocate_memory(physical, d, &req,
        ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT, &s->bufferMemory);
    if (r != ISABELL_SUCCESS) { s->bufferMemory = ISABELL_NULL_HANDLE; goto fail; }
    r = isabellBindBufferMemory(d, s->buffer, s->bufferMemory, 0);
    if (r != ISABELL_SUCCESS) goto fail;
    r = isabellMapMemory(d, s->bufferMemory, 0, s->bytes, 0, &s->mapped);
    if (r != ISABELL_SUCCESS) { s->mapped = NULL; goto fail; }
    r = isabellCreateCommands(device, &s->commands);
    if (r != ISABELL_SUCCESS) goto fail;
    r = isabellBeginCommands(&s->commands);
    if (r != ISABELL_SUCCESS) goto fail;

    IsabellImageSubresourceRange range = {0};
    range.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
    range.levelCount = 1; range.layerCount = 1;
    IsabellImageMemoryBarrier b = {0};
    b.sType = ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.oldLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    b.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.dstAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    b.image = s->image; b.subresourceRange = range;
    isabellCmdPipelineBarrier(s->commands.buffer, ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    IsabellClearColorValue clear;
    memcpy(clear.float32, color, sizeof(clear.float32));
    isabellCmdClearColorImage(s->commands.buffer, s->image, ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1, &range);
    b.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    b.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    b.dstAccessMask = ISABELL_ACCESS_TRANSFER_READ_BIT;
    isabellCmdPipelineBarrier(s->commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &b);
    IsabellBufferImageCopy copy = {0};
    copy.imageSubresource.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = width; copy.imageExtent.height = height; copy.imageExtent.depth = 1;
    isabellCmdCopyImageToBuffer(s->commands.buffer, s->image, ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s->buffer, 1, &copy);
    IsabellBufferMemoryBarrier host = {0};
    host.sType = ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    host.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    host.dstAccessMask = ISABELL_ACCESS_HOST_READ_BIT;
    host.srcQueueFamilyIndex = host.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    host.buffer = s->buffer; host.size = ISABELL_WHOLE_SIZE;
    isabellCmdPipelineBarrier(s->commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_HOST_BIT, 0, 0, NULL, 1, &host, 0, NULL);
    r = isabellEndCommands(&s->commands);
    if (r != ISABELL_SUCCESS) goto fail;
    *output = s;
    return ISABELL_SUCCESS;
fail:
    isabellDestroyClearSession(s);
    return r;
}

IsabellResult isabellReadClearSession(IsabellClearSession* s, unsigned char* rgba, size_t size) {
    if (!s || !rgba || size < s->bytes) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellResult r = isabellSubmitCommands(&s->device, &s->commands);
    if (r == ISABELL_SUCCESS) memcpy(rgba, s->mapped, s->bytes);
    return r;
}
