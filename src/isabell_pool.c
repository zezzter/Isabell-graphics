#include "isabell_pool.h"
#include <stdlib.h>
#include <string.h>

typedef struct Block {
    IsabellDeviceSize offset, size;
    uint64_t id;
    struct Block *prev, *next;
} Block;
struct IsabellBufferPool {
    IsabellGraphicsDevice graphics;
    IsabellPhysicalDevice physical;
    IsabellDevice device;
    int deviceLocal;
    IsabellBuffer buffer;
    IsabellDeviceMemory memory;
    void* mapped;
    uint64_t nextId;
    IsabellDeviceSize capacity,allocationBytes;
    Block* blocks;
    Block* recycled;
};
static Block* acquire_block(IsabellBufferPool* p) {
    Block* b=p->recycled;
    if (b) { p->recycled=b->next; memset(b,0,sizeof(*b)); return b; }
    return calloc(1,sizeof(*b));
}
static void recycle_block(IsabellBufferPool* p,Block* b) {
    if (!b) return;
    b->next=p->recycled; p->recycled=b;
}

void isabellDestroyBufferPool(IsabellBufferPool* p) {
    if (!p) return;
    if (p->mapped) isabellUnmapMemory(p->device,p->memory);
    if (p->buffer) isabellDestroyBuffer(p->device,p->buffer,NULL);
    if (p->memory) isabellFreeMemory(p->device,p->memory,NULL);
    Block* b=p->blocks;
    while (b) { Block* next=b->next; free(b); b=next; }
    b=p->recycled;
    while (b) { Block* next=b->next; free(b); b=next; }
    free(p);
}

static IsabellResult create_pool(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    IsabellDeviceSize capacity, IsabellBufferUsageFlags usage, int local, IsabellBufferPool** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!physical || !d || !d->handle || !capacity || capacity > SIZE_MAX || !usage)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferPool* p=calloc(1,sizeof(*p));
    if (!p) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    p->device=d->handle; p->graphics=*d; p->physical=physical; p->deviceLocal=local; p->nextId=1;
    p->blocks=calloc(1,sizeof(*p->blocks));
    if (!p->blocks) { free(p); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    p->blocks->size=capacity; p->capacity=capacity;
    IsabellBufferCreateInfo bi={0};
    bi.sType=ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size=capacity;
    bi.usage=usage | (local ? ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT : 0); bi.sharingMode=ISABELL_SHARING_MODE_EXCLUSIVE;
    IsabellResult r=isabellCreateBuffer(d->handle,&bi,NULL,&p->buffer);
    if (r!=ISABELL_SUCCESS) { p->buffer=ISABELL_NULL_HANDLE; goto fail; }
    IsabellMemoryRequirements req;
    IsabellPhysicalDeviceMemoryProperties props;
    isabellGetBufferMemoryRequirements(d->handle,p->buffer,&req);
    p->allocationBytes=req.size;
    isabellGetPhysicalDeviceMemoryProperties(physical,&props);
    uint32_t type=UINT32_MAX;
    IsabellMemoryPropertyFlags flags=local ? ISABELL_MEMORY_PROPERTY_DEVICE_LOCAL_BIT :
        (ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    for (uint32_t i=0;i<props.memoryTypeCount;i++)
        if ((req.memoryTypeBits & (1u<<i)) && (props.memoryTypes[i].propertyFlags & flags)==flags) { type=i; break; }
    if (type==UINT32_MAX) { r=ISABELL_ERROR_FEATURE_NOT_PRESENT; goto fail; }
    IsabellMemoryAllocateInfo ai={0};
    ai.sType=ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize=req.size; ai.memoryTypeIndex=type;
    r=isabellAllocateMemory(d->handle,&ai,NULL,&p->memory);
    if (r!=ISABELL_SUCCESS) { p->memory=ISABELL_NULL_HANDLE; goto fail; }
    r=isabellBindBufferMemory(d->handle,p->buffer,p->memory,0);
    if (r!=ISABELL_SUCCESS) goto fail;
    if (!local) {
        r=isabellMapMemory(d->handle,p->memory,0,capacity,0,&p->mapped);
        if (r!=ISABELL_SUCCESS) { p->mapped=NULL; goto fail; }
    }
    *out=p; return ISABELL_SUCCESS;
fail:
    isabellDestroyBufferPool(p); return r;
}

IsabellResult isabellCreateBufferPool(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    IsabellDeviceSize size,IsabellBufferUsageFlags usage,IsabellBufferPool** out) {
    return create_pool(p,d,size,usage,0,out);
}
IsabellResult isabellCreateDeviceBufferPool(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    IsabellDeviceSize size,IsabellBufferUsageFlags usage,IsabellBufferPool** out) {
    return create_pool(p,d,size,usage,1,out);
}

IsabellBuffer isabellGetPoolBuffer(const IsabellBufferPool* p) {
    return p ? p->buffer : ISABELL_NULL_HANDLE;
}

int isabellGetPoolStats(const IsabellBufferPool* p,IsabellPoolStats* out) {
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!p) return 0;
    out->capacity=p->capacity; out->deviceAllocationBytes=p->allocationBytes;
    for (const Block* b=p->blocks;b;b=b->next) {
        if (b->id) { out->allocated+=b->size; out->liveSlices++; }
        else { out->freeBytes+=b->size; if (b->size>out->largestFree) out->largestFree=b->size; }
    }
    return 1;
}

static void insert_after(Block* b, Block* n) {
    n->prev=b; n->next=b->next;
    if (n->next) n->next->prev=n;
    b->next=n;
}
IsabellResult isabellAllocatePoolSlice(IsabellBufferPool* p, IsabellDeviceSize size,
    IsabellDeviceSize alignment, IsabellBufferSlice* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!p || !size || !alignment || !p->nextId) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (Block* b=p->blocks;b;b=b->next) {
        if (b->id) continue;
        IsabellDeviceSize pad=(alignment-b->offset%alignment)%alignment;
        if (pad>b->size || size>b->size-pad) continue;
        IsabellDeviceSize tail=b->size-pad-size;
        Block *prefix=NULL,*suffix=NULL;
        if (pad) { prefix=acquire_block(p); if (!prefix) return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        if (tail) {
            suffix=acquire_block(p);
            if (!suffix) { recycle_block(p,prefix); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        }
        if (prefix) {
            prefix->offset=b->offset; prefix->size=pad; prefix->prev=b->prev; prefix->next=b;
            if (b->prev) b->prev->next=prefix; else p->blocks=prefix;
            b->prev=prefix;
        }
        b->offset+=pad; b->size=size; b->id=p->nextId++;
        if (suffix) { suffix->offset=b->offset+size; suffix->size=tail; insert_after(b,suffix); }
        out->offset=b->offset; out->size=size; out->id=b->id;
        out->mapped=p->mapped ? (char*)p->mapped+(size_t)b->offset : NULL;
        return ISABELL_SUCCESS;
    }
    return ISABELL_ERROR_OUT_OF_DEVICE_MEMORY;
}
static void merge_next(IsabellBufferPool* p,Block* b) {
    Block* n=b->next;
    b->size+=n->size; b->next=n->next;
    if (b->next) b->next->prev=b;
    recycle_block(p,n);
}
int isabellReleasePoolSlice(IsabellBufferPool* p, IsabellBufferSlice* slice) {
    if (!p || !slice || !slice->id) return 0;
    for (Block* b=p->blocks;b;b=b->next) {
        if (b->id!=slice->id || b->offset!=slice->offset || b->size!=slice->size) continue;
        b->id=0;
        if (b->next && !b->next->id) merge_next(p,b);
        if (b->prev && !b->prev->id) merge_next(p,b->prev);
        memset(slice,0,sizeof(*slice)); return 1;
    }
    return 0;
}

IsabellResult isabellUploadDevicePoolSlice(IsabellBufferPool* p,const IsabellBufferSlice* slice,
    const void* data,size_t bytes) {
    if (!p || !p->deviceLocal || !slice || !slice->id || !data || !bytes || bytes>slice->size ||
        slice->offset%4 || bytes%4) return ISABELL_ERROR_INITIALIZATION_FAILED;
    Block* found=p->blocks;
    while (found && (found->id!=slice->id || found->offset!=slice->offset || found->size!=slice->size)) found=found->next;
    if (!found) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBuffer staging=ISABELL_NULL_HANDLE;
    IsabellDeviceMemory memory=ISABELL_NULL_HANDLE;
    IsabellCommands commands={0};
    IsabellBufferCreateInfo bi={0};
    bi.sType=ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size=bytes;
    bi.usage=ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT; bi.sharingMode=ISABELL_SHARING_MODE_EXCLUSIVE;
    IsabellResult r=isabellCreateBuffer(p->device,&bi,NULL,&staging);
    if (r!=ISABELL_SUCCESS) { staging=ISABELL_NULL_HANDLE; goto done; }
    IsabellMemoryRequirements req; IsabellPhysicalDeviceMemoryProperties props;
    isabellGetBufferMemoryRequirements(p->device,staging,&req);
    isabellGetPhysicalDeviceMemoryProperties(p->physical,&props);
    uint32_t type=UINT32_MAX;
    IsabellMemoryPropertyFlags flags=ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT|ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (uint32_t i=0;i<props.memoryTypeCount;i++)
        if ((req.memoryTypeBits & (1u<<i)) && (props.memoryTypes[i].propertyFlags & flags)==flags) { type=i; break; }
    if (type==UINT32_MAX) { r=ISABELL_ERROR_FEATURE_NOT_PRESENT; goto done; }
    IsabellMemoryAllocateInfo ai={0};
    ai.sType=ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize=req.size; ai.memoryTypeIndex=type;
    r=isabellAllocateMemory(p->device,&ai,NULL,&memory);
    if (r!=ISABELL_SUCCESS) { memory=ISABELL_NULL_HANDLE; goto done; }
    r=isabellBindBufferMemory(p->device,staging,memory,0);
    if (r!=ISABELL_SUCCESS) goto done;
    void* mapped=NULL;
    r=isabellMapMemory(p->device,memory,0,bytes,0,&mapped);
    if (r!=ISABELL_SUCCESS) goto done;
    memcpy(mapped,data,bytes); isabellUnmapMemory(p->device,memory);
    r=isabellCreateCommands(&p->graphics,&commands);
    if (r!=ISABELL_SUCCESS) goto done;
    r=isabellBeginCommands(&commands);
    if (r!=ISABELL_SUCCESS) goto done;
    IsabellBufferMemoryBarrier barrier={0};
    barrier.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    barrier.srcAccessMask=ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT;
    barrier.dstAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.buffer=p->buffer; barrier.offset=slice->offset; barrier.size=bytes;
    isabellCmdPipelineBarrier(commands.buffer,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,
        ISABELL_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,1,&barrier,0,NULL);
    IsabellBufferCopy copy={0}; copy.dstOffset=slice->offset; copy.size=bytes;
    isabellCmdCopyBuffer(commands.buffer,staging,p->buffer,1,&copy);
    barrier.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask=ISABELL_ACCESS_MEMORY_READ_BIT|ISABELL_ACCESS_MEMORY_WRITE_BIT;
    isabellCmdPipelineBarrier(commands.buffer,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,NULL,1,&barrier,0,NULL);
    r=isabellEndCommands(&commands);
    if (r==ISABELL_SUCCESS) r=isabellSubmitCommands(&p->graphics,&commands);
done:
    isabellDestroyCommands(&p->graphics,&commands);
    if (staging) isabellDestroyBuffer(p->device,staging,NULL);
    if (memory) isabellFreeMemory(p->device,memory,NULL);
    return r;
}
