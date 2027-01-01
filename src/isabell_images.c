#include "isabell_images.h"
#include <string.h>

static uint32_t memory_type(IsabellPhysicalDevice physical, uint32_t bits, IsabellMemoryPropertyFlags flags) {
    IsabellPhysicalDeviceMemoryProperties props;
    isabellGetPhysicalDeviceMemoryProperties(physical, &props);
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (props.memoryTypes[i].propertyFlags & flags) == flags) return i;
    return UINT32_MAX;
}

void isabellDestroyImageResource(const IsabellGraphicsDevice* d, IsabellImageResource* out) {
    if (!d || !d->handle || !out) return;
    if (out->view) isabellDestroyImageView(d->handle, out->view, NULL);
    if (out->image) isabellDestroyImage(d->handle, out->image, NULL);
    if (out->memory) isabellFreeMemory(d->handle, out->memory, NULL);
    memset(out, 0, sizeof(*out));
}

static IsabellResult create_image(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    uint32_t width, uint32_t height, IsabellFormat format, IsabellImageUsageFlags usage,
    IsabellImageAspectFlags aspect, uint32_t levels, IsabellImageResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!physical || !d || !d->handle || !width || !height) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellImageCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = ISABELL_IMAGE_TYPE_2D; info.format = format;
    info.extent.width = width; info.extent.height = height; info.extent.depth = 1;
    info.mipLevels = levels; info.arrayLayers = 1; info.samples = ISABELL_SAMPLE_COUNT_1_BIT;
    info.tiling = ISABELL_IMAGE_TILING_OPTIMAL; info.usage = usage;
    info.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE; info.initialLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED;
    IsabellResult r = isabellCreateImage(d->handle, &info, NULL, &out->image);
    if (r != ISABELL_SUCCESS) { out->image = ISABELL_NULL_HANDLE; goto fail; }
    IsabellMemoryRequirements req;
    isabellGetImageMemoryRequirements(d->handle, out->image, &req);
    uint32_t type = memory_type(physical, req.memoryTypeBits, ISABELL_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type == UINT32_MAX) { r = ISABELL_ERROR_FEATURE_NOT_PRESENT; goto fail; }
    IsabellMemoryAllocateInfo alloc = {0};
    alloc.sType = ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; alloc.allocationSize = req.size; alloc.memoryTypeIndex = type;
    r = isabellAllocateMemory(d->handle, &alloc, NULL, &out->memory);
    if (r != ISABELL_SUCCESS) { out->memory = ISABELL_NULL_HANDLE; goto fail; }
    r = isabellBindImageMemory(d->handle, out->image, out->memory, 0);
    if (r != ISABELL_SUCCESS) goto fail;
    IsabellImageViewCreateInfo view = {0};
    view.sType = ISABELL_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; view.image = out->image;
    view.viewType = ISABELL_IMAGE_VIEW_TYPE_2D; view.format = format;
    view.subresourceRange.aspectMask = aspect; view.subresourceRange.levelCount = levels; view.subresourceRange.layerCount = 1;
    r = isabellCreateImageView(d->handle, &view, NULL, &out->view);
    if (r == ISABELL_SUCCESS) return r;
    out->view = ISABELL_NULL_HANDLE;
fail:
    isabellDestroyImageResource(d, out);
    return r;
}

IsabellResult isabellCreateDepthImage(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    uint32_t width, uint32_t height, IsabellFormat format, IsabellImageResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    /* Depth-only formats. */
    if (format != ISABELL_FORMAT_D32_SFLOAT && format != ISABELL_FORMAT_D16_UNORM)
        return ISABELL_ERROR_FORMAT_NOT_SUPPORTED;
    return create_image(physical, d, width, height, format, ISABELL_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        ISABELL_IMAGE_ASPECT_DEPTH_BIT, 1, out);
}

IsabellResult isabellCreateRenderImage(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    uint32_t width, uint32_t height, IsabellFormat format, IsabellImageResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!physical || format == ISABELL_FORMAT_UNDEFINED) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellFormatProperties props;
    isabellGetPhysicalDeviceFormatProperties(physical, format, &props);
    IsabellFormatFeatureFlags needed = ISABELL_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | ISABELL_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    if ((props.optimalTilingFeatures & needed) != needed) return ISABELL_ERROR_FORMAT_NOT_SUPPORTED;
    return create_image(physical, d, width, height, format,
        ISABELL_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | ISABELL_IMAGE_USAGE_SAMPLED_BIT | ISABELL_IMAGE_USAGE_TRANSFER_SRC_BIT,
        ISABELL_IMAGE_ASPECT_COLOR_BIT, 1, out);
}

static IsabellResult create_texture(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    uint32_t width, uint32_t height, const void* pixels, size_t bytes, int mipmapped,
    uint32_t* mipLevels, IsabellImageResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!physical || !d || !d->handle || !pixels || !width || !height ||
        width > SIZE_MAX / 4 / height || bytes != (size_t)width * height * 4)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t levels = 1;
    if (mipmapped) {
        uint32_t dim = width > height ? width : height;
        while (dim > 1) { dim /= 2; ++levels; }
        if (levels > 1) {
            IsabellFormatProperties props;
            isabellGetPhysicalDeviceFormatProperties(physical, ISABELL_FORMAT_R8G8B8A8_UNORM, &props);
            IsabellFormatFeatureFlags need = ISABELL_FORMAT_FEATURE_BLIT_SRC_BIT | ISABELL_FORMAT_FEATURE_BLIT_DST_BIT |
                ISABELL_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
            if ((props.optimalTilingFeatures & need) != need) return ISABELL_ERROR_FORMAT_NOT_SUPPORTED;
        }
    }
    IsabellResult r = create_image(physical, d, width, height, ISABELL_FORMAT_R8G8B8A8_UNORM,
        ISABELL_IMAGE_USAGE_TRANSFER_DST_BIT | ISABELL_IMAGE_USAGE_SAMPLED_BIT |
        (levels > 1 ? ISABELL_IMAGE_USAGE_TRANSFER_SRC_BIT : 0), ISABELL_IMAGE_ASPECT_COLOR_BIT, levels, out);
    if (r != ISABELL_SUCCESS) return r;
    IsabellBuffer buffer = ISABELL_NULL_HANDLE;
    IsabellDeviceMemory memory = ISABELL_NULL_HANDLE;
    IsabellCommands commands = {0};
    IsabellBufferCreateInfo bi = {0};
    bi.sType = ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = bytes;
    bi.usage = ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT; bi.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    r = isabellCreateBuffer(d->handle, &bi, NULL, &buffer);
    if (r != ISABELL_SUCCESS) { buffer = ISABELL_NULL_HANDLE; goto done; }
    IsabellMemoryRequirements req;
    isabellGetBufferMemoryRequirements(d->handle, buffer, &req);
    uint32_t type = memory_type(physical, req.memoryTypeBits,
        ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (type == UINT32_MAX) { r = ISABELL_ERROR_FEATURE_NOT_PRESENT; goto done; }
    IsabellMemoryAllocateInfo alloc = {0};
    alloc.sType = ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; alloc.allocationSize = req.size; alloc.memoryTypeIndex = type;
    r = isabellAllocateMemory(d->handle, &alloc, NULL, &memory);
    if (r != ISABELL_SUCCESS) { memory = ISABELL_NULL_HANDLE; goto done; }
    r = isabellBindBufferMemory(d->handle, buffer, memory, 0);
    if (r != ISABELL_SUCCESS) goto done;
    void* mapped = NULL;
    r = isabellMapMemory(d->handle, memory, 0, bytes, 0, &mapped);
    if (r != ISABELL_SUCCESS) goto done;
    memcpy(mapped, pixels, bytes); isabellUnmapMemory(d->handle, memory);
    r = isabellCreateCommands(d, &commands);
    if (r != ISABELL_SUCCESS) goto done;
    r = isabellBeginCommands(&commands);
    if (r != ISABELL_SUCCESS) goto done;
    IsabellImageMemoryBarrier barrier = {0};
    barrier.sType = ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = ISABELL_IMAGE_LAYOUT_UNDEFINED; barrier.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.dstAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.image = out->image; barrier.subresourceRange.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = levels; barrier.subresourceRange.layerCount = 1;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    IsabellBufferImageCopy copy = {0};
    copy.imageSubresource.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT; copy.imageSubresource.layerCount = 1;
    copy.imageExtent.width = width; copy.imageExtent.height = height; copy.imageExtent.depth = 1;
    isabellCmdCopyBufferToImage(commands.buffer, buffer, out->image, ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    int32_t sw = (int32_t)width, sh = (int32_t)height;
    for (uint32_t i = 1; i < levels; ++i) {
        barrier.subresourceRange.baseMipLevel = i - 1; barrier.subresourceRange.levelCount = 1;
        barrier.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask = ISABELL_ACCESS_TRANSFER_READ_BIT;
        isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
            ISABELL_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
        int32_t dw = sw > 1 ? sw / 2 : 1, dh = sh > 1 ? sh / 2 : 1;
        IsabellImageBlit blit = {0};
        blit.srcSubresource.aspectMask = blit.dstSubresource.aspectMask = ISABELL_IMAGE_ASPECT_COLOR_BIT;
        blit.srcSubresource.mipLevel = i - 1; blit.dstSubresource.mipLevel = i;
        blit.srcSubresource.layerCount = blit.dstSubresource.layerCount = 1;
        blit.srcOffsets[1].x = sw; blit.srcOffsets[1].y = sh; blit.srcOffsets[1].z = 1;
        blit.dstOffsets[1].x = dw; blit.dstOffsets[1].y = dh; blit.dstOffsets[1].z = 1;
        isabellCmdBlitImage(commands.buffer, out->image, ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            out->image, ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, ISABELL_FILTER_LINEAR);
        barrier.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.newLayout = ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = ISABELL_ACCESS_TRANSFER_READ_BIT; barrier.dstAccessMask = ISABELL_ACCESS_SHADER_READ_BIT;
        isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
            ISABELL_PIPELINE_STAGE_ALL_GRAPHICS_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
        sw = dw; sh = dh;
    }
    barrier.subresourceRange.baseMipLevel = levels - 1; barrier.subresourceRange.levelCount = 1;
    barrier.oldLayout = ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier.newLayout = ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask = ISABELL_ACCESS_SHADER_READ_BIT;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_ALL_GRAPHICS_BIT, 0, 0, NULL, 0, NULL, 1, &barrier);
    r = isabellEndCommands(&commands);
    if (r == ISABELL_SUCCESS) r = isabellSubmitCommands(d, &commands);
done:
    isabellDestroyCommands(d, &commands);
    if (buffer) isabellDestroyBuffer(d->handle, buffer, NULL);
    if (memory) isabellFreeMemory(d->handle, memory, NULL);
    if (r != ISABELL_SUCCESS) isabellDestroyImageResource(d, out);
    else if (mipLevels) *mipLevels = levels;
    return r;
}

IsabellResult isabellCreateTextureRGBA8(IsabellPhysicalDevice p, const IsabellGraphicsDevice* d,
    uint32_t w, uint32_t h, const void* pixels, size_t bytes, IsabellImageResource* out) {
    return create_texture(p, d, w, h, pixels, bytes, 0, NULL, out);
}
IsabellResult isabellCreateMipTextureRGBA8(IsabellPhysicalDevice p, const IsabellGraphicsDevice* d,
    uint32_t w, uint32_t h, const void* pixels, size_t bytes, uint32_t* levels, IsabellImageResource* out) {
    if (!levels) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *levels = 0;
    return create_texture(p, d, w, h, pixels, bytes, 1, levels, out);
}

IsabellResult isabellCreateMipSampler(const IsabellGraphicsDevice* d, IsabellFilter filter, uint32_t levels, IsabellSampler* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out = ISABELL_NULL_HANDLE;
    if (!levels || !d || !d->handle || (filter != ISABELL_FILTER_NEAREST && filter != ISABELL_FILTER_LINEAR))
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellSamplerCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.magFilter = info.minFilter = filter; info.mipmapMode = filter == ISABELL_FILTER_LINEAR ? ISABELL_SAMPLER_MIPMAP_MODE_LINEAR : ISABELL_SAMPLER_MIPMAP_MODE_NEAREST;
    info.addressModeU = info.addressModeV = info.addressModeW = ISABELL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.maxLod = (float)(levels - 1); info.maxAnisotropy = 1;
    IsabellResult r = isabellCreateSampler(d->handle, &info, NULL, out);
    if (r != ISABELL_SUCCESS) *out = ISABELL_NULL_HANDLE;
    return r;
}
IsabellResult isabellCreateSamplerResource(const IsabellGraphicsDevice* d, IsabellFilter filter, IsabellSampler* out) {
    return isabellCreateMipSampler(d, filter, 1, out);
}
void isabellDestroySamplerResource(const IsabellGraphicsDevice* d, IsabellSampler sampler) {
    if (d && d->handle && sampler) isabellDestroySampler(d->handle, sampler, NULL);
}
