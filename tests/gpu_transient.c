#include "isabell_transient_graph.h"
#include "isabell_upload.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static IsabellResult record(IsabellCommandBuffer cmd,void* data) { (void)cmd; (void)data; return ISABELL_SUCCESS; }
int main(void) {
    int result=1; IsabellContext c={0}; IsabellGraphicsDevice d={0}; IsabellPhysicalDevice* p=NULL;
    IsabellTransientGraph* graph=NULL; IsabellBufferPool* pool=NULL; uint32_t count=0;
    IsabellImageArena arena={0}; IsabellImageResource arenaImages[2]={{0}};
    IsabellUploadQueue* uploads=NULL; IsabellImageResource image={0}; IsabellCommands commands={0};
    CHECK(isabellCreateContext(&c,"Transient test")==ISABELL_SUCCESS);
    CHECK(isabellEnumerateAdapters(&c,&count,NULL)==ISABELL_SUCCESS && count);
    p=calloc(count,sizeof(*p)); CHECK(p);
    CHECK(isabellEnumerateAdapters(&c,&count,p)==ISABELL_SUCCESS);
    CHECK(isabellCreateGraphicsDevice(p[0],&d)==ISABELL_SUCCESS);
    IsabellRenderImageSpec specs[2]={{16,16,ISABELL_FORMAT_R8G8B8A8_UNORM},{32,16,ISABELL_FORMAT_R8G8B8A8_UNORM}};
    CHECK(isabellCreateImageArena(p[0],&d,specs,2,1,arenaImages,&arena)==ISABELL_ERROR_OUT_OF_DEVICE_MEMORY);
    CHECK(isabellCreateImageArena(p[0],&d,specs,2,0,arenaImages,&arena)==ISABELL_SUCCESS);
    CHECK(arena.memory && arena.bytes && arenaImages[0].view && arenaImages[1].view);
    isabellDestroyImageArena(&d,arenaImages,2,&arena);
    IsabellTransientImageDesc desc[2]={{32,32,ISABELL_FORMAT_R8G8B8A8_UNORM},{32,32,ISABELL_FORMAT_R8G8B8A8_UNORM}};
    IsabellGraphImageUse a={0,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR};
    IsabellGraphImageUse b={0,ISABELL_GRAPH_SAMPLED,ISABELL_GRAPH_SAMPLED};
    IsabellGraphImageUse e={1,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR};
    IsabellImagePass passes[]={{{0,record,NULL},1,&a},{{0,record,NULL},1,&b},{{0,record,NULL},1,&e}};
    CHECK(isabellCreateTransientGraph(p[0],&d,desc,2,passes,3,1,&graph)==ISABELL_ERROR_OUT_OF_DEVICE_MEMORY && !graph);
    CHECK(isabellCreateTransientGraph(p[0],&d,desc,2,passes,3,0,&graph)==ISABELL_SUCCESS);
    CHECK(isabellTransientGraphSlots(graph)==1 && isabellTransientGraphBytes(graph)>0);
    CHECK(isabellGetTransientImage(graph,0)==isabellGetTransientImage(graph,1));
    CHECK(isabellCreateBufferPool(p[0],&d,1024,ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,&pool)==ISABELL_SUCCESS);
    IsabellBufferSlice x,y; IsabellPoolStats stats;
    CHECK(isabellAllocatePoolSlice(pool,128,16,&x)==ISABELL_SUCCESS);
    CHECK(isabellAllocatePoolSlice(pool,256,16,&y)==ISABELL_SUCCESS);
    CHECK(isabellGetPoolStats(pool,&stats) && stats.allocated==384 && stats.freeBytes==640 && stats.liveSlices==2);
    CHECK(isabellReleasePoolSlice(pool,&x) && isabellReleasePoolSlice(pool,&y));
    CHECK(isabellGetPoolStats(pool,&stats) && stats.largestFree==1024);
    unsigned char pixels[64]; for (unsigned i=0;i<64;i++) pixels[i]=(unsigned char)(i*3);
    CHECK(isabellCreateUploadImage(p[0],&d,4,4,0,&image)==ISABELL_SUCCESS);
    CHECK(isabellCreateUploadQueue(p[0],&d,2,256,&uploads)==ISABELL_SUCCESS);
    CHECK(isabellQueueImageUpload(uploads,image.image,4,4,pixels,sizeof(pixels),
        ISABELL_IMAGE_LAYOUT_UNDEFINED,ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,0)==ISABELL_SUCCESS);
    CHECK(isabellFlushUploads(uploads,UINT64_MAX)==ISABELL_SUCCESS);
    CHECK(isabellAllocatePoolSlice(pool,64,4,&x)==ISABELL_SUCCESS);
    CHECK(isabellCreateCommands(&d,&commands)==ISABELL_SUCCESS);
    CHECK(isabellBeginCommands(&commands)==ISABELL_SUCCESS);
    IsabellImageMemoryBarrier barrier={0}; barrier.sType=ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask=ISABELL_ACCESS_SHADER_READ_BIT; barrier.dstAccessMask=ISABELL_ACCESS_TRANSFER_READ_BIT;
    barrier.oldLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; barrier.newLayout=ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    barrier.image=image.image; barrier.subresourceRange.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount=barrier.subresourceRange.layerCount=1;
    isabellCmdPipelineBarrier(commands.buffer,ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
        0,0,NULL,0,NULL,1,&barrier);
    IsabellBufferImageCopy copy={0}; copy.bufferOffset=x.offset; copy.imageSubresource.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount=1; copy.imageExtent=(IsabellExtent3D){4,4,1};
    isabellCmdCopyImageToBuffer(commands.buffer,image.image,ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        isabellGetPoolBuffer(pool),1,&copy);
    IsabellBufferMemoryBarrier host={0}; host.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    host.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; host.dstAccessMask=ISABELL_ACCESS_HOST_READ_BIT;
    host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    host.buffer=isabellGetPoolBuffer(pool); host.offset=x.offset; host.size=x.size;
    isabellCmdPipelineBarrier(commands.buffer,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_HOST_BIT,
        0,0,NULL,1,&host,0,NULL);
    CHECK(isabellEndCommands(&commands)==ISABELL_SUCCESS);
    CHECK(isabellSubmitCommands(&d,&commands)==ISABELL_SUCCESS);
    CHECK(!memcmp(x.mapped,pixels,64));
    puts("Transient graph, pool and image upload tests passed"); result=0;
done:
    isabellDestroyImageArena(&d,arenaImages,2,&arena);
    if (d.handle) isabellDeviceWaitIdle(d.handle);
    isabellDestroyCommands(&d,&commands); isabellDestroyUploadQueue(uploads);
    isabellDestroyImageResource(&d,&image);
    isabellDestroyBufferPool(pool); isabellDestroyTransientGraph(graph);
    isabellDestroyGraphicsDevice(&d); isabellDestroyContext(&c); free(p); return result;
}
