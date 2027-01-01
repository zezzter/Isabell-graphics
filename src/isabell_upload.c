#include "isabell_upload.h"
#include <stdlib.h>
#include <string.h>
struct IsabellUploadQueue {
    IsabellFrameScheduler* frames;
    IsabellDeviceSize capacity;
    uint32_t count;
};
IsabellResult isabellCreateUploadQueue(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    uint32_t slots,IsabellDeviceSize capacity,IsabellUploadQueue** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!capacity || capacity%4) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellUploadQueue* q=calloc(1,sizeof(*q));
    if (!q) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    IsabellResult r=isabellCreateFrameScheduler(p,d,slots,capacity,ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT,&q->frames);
    if (r!=ISABELL_SUCCESS) { free(q); return r; }
    q->capacity=capacity; q->count=slots; *out=q; return ISABELL_SUCCESS;
}
IsabellResult isabellQueueBufferUpload(IsabellUploadQueue* q,IsabellBuffer dst,
    IsabellDeviceSize offset,const void* data,size_t bytes,IsabellPipelineStageFlags stage,IsabellAccessFlags access) {
    if (!q || !dst || !data || !bytes || bytes>q->capacity || offset%4 || bytes%4 ||
        UINT64_MAX-offset<bytes || !stage) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellCommandBuffer cmd; uint32_t slot;
    IsabellResult r=isabellBeginFrame(q->frames,0,&cmd,&slot);
    if (r==ISABELL_TIMEOUT) return ISABELL_NOT_READY;
    if (r!=ISABELL_SUCCESS) return r;
    IsabellFrameUpload upload;
    if (!isabellAllocateFrameUpload(q->frames,bytes,4,&upload)) {
        isabellCancelFrame(q->frames); return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    }
    memcpy(upload.mapped,data,bytes);
    IsabellBufferCopy copy={upload.offset,offset,bytes};
    isabellCmdCopyBuffer(cmd,upload.buffer,dst,1,&copy);
    IsabellBufferMemoryBarrier barrier={0};
    barrier.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    barrier.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask=access;
    barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.buffer=dst; barrier.offset=offset; barrier.size=bytes;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,stage,0,0,NULL,1,&barrier,0,NULL);
    return isabellSubmitFrame(q->frames,NULL);
}
IsabellResult isabellQueueImageUpload(IsabellUploadQueue* q,IsabellImage image,
    uint32_t w,uint32_t h,const void* data,size_t bytes,IsabellImageLayout oldLayout,
    IsabellPipelineStageFlags oldStage,IsabellAccessFlags oldAccess) {
    return isabellQueueImageMipUpload(q,image,0,w,h,data,bytes,oldLayout,oldStage,oldAccess);
}
IsabellResult isabellQueueImageMipUpload(IsabellUploadQueue* q,IsabellImage image,uint32_t mip,
    uint32_t w,uint32_t h,const void* data,size_t bytes,IsabellImageLayout oldLayout,
    IsabellPipelineStageFlags oldStage,IsabellAccessFlags oldAccess) {
    if (!q || !image || !w || !h || !data || w>SIZE_MAX/4/h || bytes!=(size_t)w*h*4 ||
        bytes>q->capacity || !oldStage) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellCommandBuffer cmd; uint32_t slot;
    IsabellResult r=isabellBeginFrame(q->frames,0,&cmd,&slot);
    if (r==ISABELL_TIMEOUT) return ISABELL_NOT_READY;
    if (r!=ISABELL_SUCCESS) return r;
    IsabellFrameUpload upload;
    if (!isabellAllocateFrameUpload(q->frames,bytes,4,&upload)) {
        isabellCancelFrame(q->frames); return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    }
    memcpy(upload.mapped,data,bytes);
    IsabellImageMemoryBarrier b={0};
    b.sType=ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.srcAccessMask=oldAccess; b.dstAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT;
    b.oldLayout=oldLayout; b.newLayout=ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.image=image; b.subresourceRange.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.baseMipLevel=mip; b.subresourceRange.levelCount=1; b.subresourceRange.layerCount=1;
    isabellCmdPipelineBarrier(cmd,oldStage,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&b);
    IsabellBufferImageCopy copy={0}; copy.bufferOffset=upload.offset;
    copy.imageSubresource.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.mipLevel=mip; copy.imageSubresource.layerCount=1; copy.imageExtent=(IsabellExtent3D){w,h,1};
    isabellCmdCopyBufferToImage(cmd,upload.buffer,image,ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
    b.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_SHADER_READ_BIT;
    b.oldLayout=ISABELL_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0,0,NULL,0,NULL,1,&b);
    return isabellSubmitFrame(q->frames,NULL);
}
IsabellResult isabellFlushUploads(IsabellUploadQueue* q,uint64_t timeout) {
    if (!q) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (uint32_t i=0;i<q->count;i++) {
        IsabellResult r=isabellWaitFrameSlot(q->frames,i,timeout);
        if (r!=ISABELL_SUCCESS) return r;
    }
    return ISABELL_SUCCESS;
}
void isabellDestroyUploadQueue(IsabellUploadQueue* q) {
    if (!q) return;
    isabellDestroyFrameScheduler(q->frames); free(q);
}
