#include "isabell_pool.h"
#include <stdlib.h>
#include <string.h>

typedef struct Block {
    IsabellDeviceSize offset, size;
    uint64_t id;
    struct Block *prev, *next;
} Block;
struct IsabellBufferPool {
    IsabellDevice device;
    IsabellBuffer buffer;
    IsabellDeviceMemory memory;
    void* mapped;
    uint64_t nextId;
    Block* blocks;
};

void isabellDestroyBufferPool(IsabellBufferPool* p) {
    if (!p) return;
    if (p->mapped) isabellUnmapMemory(p->device,p->memory);
    if (p->buffer) isabellDestroyBuffer(p->device,p->buffer,NULL);
    if (p->memory) isabellFreeMemory(p->device,p->memory,NULL);
    Block* b=p->blocks;
    while (b) { Block* next=b->next; free(b); b=next; }
    free(p);
}

IsabellResult isabellCreateBufferPool(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    IsabellDeviceSize capacity, IsabellBufferUsageFlags usage, IsabellBufferPool** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!physical || !d || !d->handle || !capacity || capacity > SIZE_MAX || !usage)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellBufferPool* p=calloc(1,sizeof(*p));
    if (!p) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    p->device=d->handle; p->nextId=1;
    p->blocks=calloc(1,sizeof(*p->blocks));
    if (!p->blocks) { free(p); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    p->blocks->size=capacity;
    IsabellBufferCreateInfo bi={0};
    bi.sType=ISABELL_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size=capacity;
    bi.usage=usage; bi.sharingMode=ISABELL_SHARING_MODE_EXCLUSIVE;
    IsabellResult r=isabellCreateBuffer(d->handle,&bi,NULL,&p->buffer);
    if (r!=ISABELL_SUCCESS) { p->buffer=ISABELL_NULL_HANDLE; goto fail; }
    IsabellMemoryRequirements req;
    IsabellPhysicalDeviceMemoryProperties props;
    isabellGetBufferMemoryRequirements(d->handle,p->buffer,&req);
    isabellGetPhysicalDeviceMemoryProperties(physical,&props);
    uint32_t type=UINT32_MAX;
    IsabellMemoryPropertyFlags flags=ISABELL_MEMORY_PROPERTY_HOST_VISIBLE_BIT | ISABELL_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (uint32_t i=0;i<props.memoryTypeCount;i++)
        if ((req.memoryTypeBits & (1u<<i)) && (props.memoryTypes[i].propertyFlags & flags)==flags) { type=i; break; }
    if (type==UINT32_MAX) { r=ISABELL_ERROR_FEATURE_NOT_PRESENT; goto fail; }
    IsabellMemoryAllocateInfo ai={0};
    ai.sType=ISABELL_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize=req.size; ai.memoryTypeIndex=type;
    r=isabellAllocateMemory(d->handle,&ai,NULL,&p->memory);
    if (r!=ISABELL_SUCCESS) { p->memory=ISABELL_NULL_HANDLE; goto fail; }
    r=isabellBindBufferMemory(d->handle,p->buffer,p->memory,0);
    if (r!=ISABELL_SUCCESS) goto fail;
    r=isabellMapMemory(d->handle,p->memory,0,capacity,0,&p->mapped);
    if (r!=ISABELL_SUCCESS) { p->mapped=NULL; goto fail; }
    *out=p; return ISABELL_SUCCESS;
fail:
    isabellDestroyBufferPool(p); return r;
}

IsabellBuffer isabellGetPoolBuffer(const IsabellBufferPool* p) {
    return p ? p->buffer : ISABELL_NULL_HANDLE;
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
        if (pad) { prefix=calloc(1,sizeof(*prefix)); if (!prefix) return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        if (tail) {
            suffix=calloc(1,sizeof(*suffix));
            if (!suffix) { free(prefix); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        }
        if (prefix) {
            prefix->offset=b->offset; prefix->size=pad; prefix->prev=b->prev; prefix->next=b;
            if (b->prev) b->prev->next=prefix; else p->blocks=prefix;
            b->prev=prefix;
        }
        b->offset+=pad; b->size=size; b->id=p->nextId++;
        if (suffix) { suffix->offset=b->offset+size; suffix->size=tail; insert_after(b,suffix); }
        out->offset=b->offset; out->size=size; out->id=b->id;
        out->mapped=(char*)p->mapped+(size_t)b->offset;
        return ISABELL_SUCCESS;
    }
    return ISABELL_ERROR_OUT_OF_DEVICE_MEMORY;
}
static void merge_next(Block* b) {
    Block* n=b->next;
    b->size+=n->size; b->next=n->next;
    if (b->next) b->next->prev=b;
    free(n);
}
int isabellReleasePoolSlice(IsabellBufferPool* p, IsabellBufferSlice* slice) {
    if (!p || !slice || !slice->id) return 0;
    for (Block* b=p->blocks;b;b=b->next) {
        if (b->id!=slice->id || b->offset!=slice->offset || b->size!=slice->size) continue;
        b->id=0;
        if (b->next && !b->next->id) merge_next(b);
        if (b->prev && !b->prev->id) merge_next(b->prev);
        memset(slice,0,sizeof(*slice)); return 1;
    }
    return 0;
}
