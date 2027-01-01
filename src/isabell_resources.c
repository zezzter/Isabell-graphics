#include "isabell_resources.h"
#include <string.h>

static IsabellResult make_buffer(IsabellPhysicalDevice physical, IsabellDevice device,
    IsabellDeviceSize size, IsabellBufferUsageFlags usage, IsabellMemoryPropertyFlags flags,
    IsabellBufferResource* out) {
    IsabellBufferCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size; info.usage = usage; info.sharingMode = ISABELL_SHARING_MODE_EXCLUSIVE;
    IsabellResult r = isabellCreateBuffer(device, &info, NULL, &out->buffer);
    if (r != ISABELL_SUCCESS) { out->buffer = ISABELL_NULL_HANDLE; return r; }
    IsabellMemoryRequirements req;
    IsabellPhysicalDeviceMemoryProperties props;
    isabellGetBufferMemoryRequirements(device, out->buffer, &req);
    isabellGetPhysicalDeviceMemoryProperties(physical, &props);
    uint32_t type = UINT32_MAX;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if ((req.memoryTypeBits & (1u << i)) && (props.memoryTypes[i].propertyFlags & flags) == flags) {
            type = i; break;
        }
    if (type == UINT32_MAX) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellMemoryAllocateInfo alloc = {0};
    alloc.sType = ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size; alloc.memoryTypeIndex = type;
    r = isabellAllocateMemory(device, &alloc, NULL, &out->memory);
    if (r != ISABELL_SUCCESS) { out->memory = ISABELL_NULL_HANDLE; return r; }
    r = isabellBindBufferMemory(device, out->buffer, out->memory, 0);
    if (r == ISABELL_SUCCESS) out->size = size;
    return r;
}

void isabellDestroyBufferResource(const IsabellGraphicsDevice* device, IsabellBufferResource* resource) {
    if (!device || !device->handle || !resource) return;
    if (resource->buffer) isabellDestroyBuffer(device->handle, resource->buffer, NULL);
    if (resource->memory) isabellFreeMemory(device->handle, resource->memory, NULL);
    memset(resource, 0, sizeof(*resource));
}

IsabellResult isabellCreateBufferResource(IsabellPhysicalDevice physical,
    const IsabellGraphicsDevice* device, IsabellDeviceSize size,
    IsabellBufferUsageFlags usage, const void* data, IsabellBufferResource* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out, 0, sizeof(*out));
    if (!physical || !device || !device->handle || !size || !usage ||
        (data && size > SIZE_MAX)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferResource staging = {0};
    IsabellCommands commands = {0};
    IsabellResult r = make_buffer(physical, device->handle, size,
        usage | (data ? ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT : 0),
        ISABELL_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, out);
    if (r != ISABELL_SUCCESS) goto done;
    if (!data) return ISABELL_SUCCESS;
    r = make_buffer(physical, device->handle, size, ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT,
        ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT, &staging);
    if (r != ISABELL_SUCCESS) goto done;
    void* mapped = NULL;
    r = isabellMapMemory(device->handle, staging.memory, 0, size, 0, &mapped);
    if (r != ISABELL_SUCCESS) goto done;
    memcpy(mapped, data, (size_t)size);
    isabellUnmapMemory(device->handle, staging.memory);
    r = isabellCreateCommands(device, &commands);
    if (r != ISABELL_SUCCESS) goto done;
    r = isabellBeginCommands(&commands);
    if (r != ISABELL_SUCCESS) goto done;
    IsabellBufferCopy copy = {0}; copy.size = size;
    isabellCmdCopyBuffer(commands.buffer, staging.buffer, out->buffer, 1, &copy);
    IsabellBufferMemoryBarrier barrier = {0};
    barrier.sType = ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    barrier.srcAccessMask = ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = ISABELL_ACCESS_MEMORY_READ_BIT | ISABELL_ACCESS_MEMORY_WRITE_BIT;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.buffer = out->buffer; barrier.size = ISABELL_WHOLE_SIZE;
    isabellCmdPipelineBarrier(commands.buffer, ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 1, &barrier, 0, NULL);
    r = isabellEndCommands(&commands);
    if (r == ISABELL_SUCCESS) r = isabellSubmitCommands(device, &commands);
done:
    isabellDestroyCommands(device, &commands);
    isabellDestroyBufferResource(device, &staging);
    if (r != ISABELL_SUCCESS) isabellDestroyBufferResource(device, out);
    return r;
}

IsabellResult isabellLoadShaderSpirv(const IsabellGraphicsDevice* device,
    const uint32_t* words, size_t bytes, IsabellShaderModule* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out = ISABELL_NULL_HANDLE;
    if (!device || !device->handle || !words || bytes < 20 || bytes % 4 ||
        words[0] != 0x07230203u) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellShaderModuleCreateInfo info = {0};
    info.sType = ISABELL_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = bytes; info.pCode = words;
    IsabellResult r = isabellCreateShaderModule(device->handle, &info, NULL, out);
    if (r != ISABELL_SUCCESS) *out = ISABELL_NULL_HANDLE;
    return r;
}

void isabellReleaseShader(const IsabellGraphicsDevice* device, IsabellShaderModule module) {
    if (device && device->handle && module) isabellDestroyShaderModule(device->handle, module, NULL);
}
