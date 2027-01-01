#ifndef ISABELL_UPLOAD_H_
#define ISABELL_UPLOAD_H_
#include "isabell_frame.h"
#include "isabell_images.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellUploadQueue IsabellUploadQueue;
/* Graphics-queue uploads using reusable coherent staging slots. Each upload
   must fit bytesPerSlot. Queue access must be externally synchronized. */
IsabellResult isabellCreateUploadQueue(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* device,
    uint32_t slots,IsabellDeviceSize bytesPerSlot,IsabellUploadQueue** out);
/* Enqueue one buffer copy. Returns NOT_READY if the next slot is still busy.
   Offsets and size must be multiples of four. Destination must have
   TRANSFER_DST usage and be large enough. dstStage/dstAccess describe its
   subsequent use on the graphics queue. Earlier uses must be synchronized. */
IsabellResult isabellQueueBufferUpload(IsabellUploadQueue* queue,IsabellBuffer destination,
    IsabellDeviceSize offset,const void* data,size_t bytes,
    IsabellPipelineStageFlags dstStage,IsabellAccessFlags dstAccess);
/* Queue a tightly packed RGBA8 upload into a single-mip image created with
   isabellCreateUploadImage. oldLayout/oldStage/oldAccess describe its previous
   use. The final layout is SHADER_READ_ONLY_OPTIMAL for fragment sampling. */
IsabellResult isabellQueueImageUpload(IsabellUploadQueue* queue,IsabellImage image,
    uint32_t width,uint32_t height,const void* data,size_t bytes,
    IsabellImageLayout oldLayout,IsabellPipelineStageFlags oldStage,IsabellAccessFlags oldAccess);
/* Upload one RGBA8 mip of an existing image. The caller owns view updates
   and must wait for completion before exposing the mip or destroying views. */
IsabellResult isabellQueueImageMipUpload(IsabellUploadQueue* queue,IsabellImage image,uint32_t mip,
    uint32_t width,uint32_t height,const void* data,size_t bytes,IsabellImageLayout oldLayout,
    IsabellPipelineStageFlags oldStage,IsabellAccessFlags oldAccess);
/* Wait for all queued copies. Destroy also waits. Destination resources must
   remain alive until completion. */
IsabellResult isabellFlushUploads(IsabellUploadQueue* queue,uint64_t timeoutNs);
void isabellDestroyUploadQueue(IsabellUploadQueue* queue);
#ifdef __cplusplus
}
#endif
#endif
