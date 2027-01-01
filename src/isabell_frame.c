#include "isabell_frame.h"
#include <stdlib.h>
#include <string.h>

typedef struct FrameSlot {
    IsabellCommands commands;
    IsabellFence fence;
    int pending;
    IsabellDeviceSize cursor;
} FrameSlot;
struct IsabellFrameScheduler {
    IsabellGraphicsDevice device;
    FrameSlot slots[3];
    uint32_t count,next;
    int recording;
    IsabellDeviceSize bytesPerFrame;
    IsabellBufferPool* pool;
    IsabellBufferSlice upload;
};
void isabellDestroyFrameScheduler(IsabellFrameScheduler* s) {
    if (!s) return;
    for (uint32_t i=0;i<s->count;i++) {
        FrameSlot* f=&s->slots[i];
        if (f->pending) isabellWaitForFences(s->device.handle,1,&f->fence,ISABELL_TRUE,UINT64_MAX);
        if (f->fence) isabellDestroyFence(s->device.handle,f->fence,NULL);
        isabellDestroyCommands(&s->device,&f->commands);
    }
    isabellDestroyBufferPool(s->pool);
    free(s);
}
IsabellResult isabellCreateFrameScheduler(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    uint32_t count,IsabellDeviceSize bytes,IsabellBufferUsageFlags usage,IsabellFrameScheduler** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!d || !d->handle || !d->graphicsQueue || !count || count>3 ||
        (bytes && (!p || !usage || bytes>SIZE_MAX/count))) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellFrameScheduler* s=calloc(1,sizeof(*s));
    if (!s) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    s->device=*d; s->count=count; s->bytesPerFrame=bytes;
    IsabellResult r=ISABELL_SUCCESS;
    for (uint32_t i=0;i<count;i++) {
        r=isabellCreateCommands(d,&s->slots[i].commands);
        if (r!=ISABELL_SUCCESS) goto fail;
        IsabellFenceCreateInfo fi={0};
        fi.sType=ISABELL_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        r=isabellCreateFence(d->handle,&fi,NULL,&s->slots[i].fence);
        if (r!=ISABELL_SUCCESS) { s->slots[i].fence=ISABELL_NULL_HANDLE; goto fail; }
    }
    if (bytes) {
        r=isabellCreateBufferPool(p,d,bytes*count,usage,&s->pool);
        if (r!=ISABELL_SUCCESS) goto fail;
        r=isabellAllocatePoolSlice(s->pool,bytes*count,1,&s->upload);
        if (r!=ISABELL_SUCCESS) goto fail;
    }
    *out=s; return ISABELL_SUCCESS;
fail:
    isabellDestroyFrameScheduler(s); return r;
}
IsabellResult isabellBeginFrame(IsabellFrameScheduler* s,uint64_t timeout,
    IsabellCommandBuffer* commands,uint32_t* index) {
    if (commands) *commands=NULL;
    if (!s || !commands || !index || s->recording) return ISABELL_ERROR_INITIALIZATION_FAILED;
    FrameSlot* f=&s->slots[s->next];
    if (f->pending) {
        IsabellResult r=isabellWaitForFences(s->device.handle,1,&f->fence,ISABELL_TRUE,timeout);
        if (r!=ISABELL_SUCCESS) return r;
        f->pending=0;
    }
    IsabellResult r=isabellResetCommandPool(s->device.handle,f->commands.pool,0);
    if (r!=ISABELL_SUCCESS) return r;
    r=isabellBeginCommands(&f->commands);
    if (r!=ISABELL_SUCCESS) return r;
    f->cursor=0; s->recording=1; *commands=f->commands.buffer; *index=s->next;
    return ISABELL_SUCCESS;
}
IsabellResult isabellSubmitFrame(IsabellFrameScheduler* s,const IsabellFrameSubmitInfo* info) {
    if (!s || !s->recording || (info && ((info->waitCount && (!info->waitSemaphores || !info->waitStages)) ||
        (info->signalCount && !info->signalSemaphores)))) return ISABELL_ERROR_INITIALIZATION_FAILED;
    FrameSlot* f=&s->slots[s->next];
    s->recording=0;
    IsabellResult r=isabellEndCommands(&f->commands);
    if (r!=ISABELL_SUCCESS) return r;
    r=isabellResetFences(s->device.handle,1,&f->fence);
    if (r!=ISABELL_SUCCESS) return r;
    IsabellSubmitInfo submit={0};
    submit.sType=ISABELL_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount=1; submit.pCommandBuffers=&f->commands.buffer;
    if (info) {
        submit.waitSemaphoreCount=info->waitCount; submit.pWaitSemaphores=info->waitSemaphores;
        submit.pWaitDstStageMask=info->waitStages;
        submit.signalSemaphoreCount=info->signalCount; submit.pSignalSemaphores=info->signalSemaphores;
    }
    r=isabellQueueSubmit(s->device.graphicsQueue,1,&submit,f->fence);
    if (r==ISABELL_SUCCESS) { f->pending=1; s->next=(s->next+1)%s->count; }
    return r;
}
IsabellResult isabellWaitFrameSlot(IsabellFrameScheduler* s,uint32_t index,uint64_t timeout) {
    if (!s || index>=s->count || s->recording) return ISABELL_ERROR_INITIALIZATION_FAILED;
    FrameSlot* f=&s->slots[index];
    if (!f->pending) return ISABELL_SUCCESS;
    IsabellResult r=isabellWaitForFences(s->device.handle,1,&f->fence,ISABELL_TRUE,timeout);
    if (r==ISABELL_SUCCESS) f->pending=0;
    return r;
}
void isabellCancelFrame(IsabellFrameScheduler* s) {
    if (s) s->recording=0;
}
int isabellAllocateFrameUpload(IsabellFrameScheduler* s,IsabellDeviceSize size,
    IsabellDeviceSize alignment,IsabellFrameUpload* out) {
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!s || !s->recording || !s->pool || !size || !alignment) return 0;
    FrameSlot* f=&s->slots[s->next];
    IsabellDeviceSize base=s->upload.offset+s->bytesPerFrame*s->next;
    IsabellDeviceSize at=base+f->cursor;
    IsabellDeviceSize pad=(alignment-at%alignment)%alignment;
    if (pad>s->bytesPerFrame-f->cursor || size>s->bytesPerFrame-f->cursor-pad) return 0;
    at+=pad; f->cursor+=pad+size;
    out->buffer=isabellGetPoolBuffer(s->pool); out->offset=at; out->size=size;
    out->mapped=(unsigned char*)s->upload.mapped+(size_t)(at-s->upload.offset);
    return 1;
}
