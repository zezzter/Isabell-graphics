#include "isabell_transient_graph.h"
#include "isabell_clustered.h"
#include "isabell_upload.h"
#include "isabell_resources.h"
#include "isabell_render.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { W=384,H=256,GX=12,GY=8,GZ=12 };
typedef struct Scene {
    IsabellGraphicsDevice device;
    IsabellTransientGraph* graph;
    IsabellGraphicsPipeline geometry,lighting;
    IsabellFramebuffer geometryFb,lightingFb;
    IsabellDescriptorResource descriptors;
    IsabellBufferSlice readback;
    IsabellClusterGrid grid;
} Scene;
static IsabellResult geometry(IsabellCommandBuffer cmd,void* data) {
    Scene* s=data; const float clear[4]={0,0,0,0};
    isabellCmdBeginColorPass(cmd,&s->geometry,s->geometryFb,W,H,clear);
    isabellCmdDrawVertices(cmd,&s->geometry,3,1); isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
}
static IsabellResult lighting(IsabellCommandBuffer cmd,void* data) {
    Scene* s=data; const float clear[4]={0,0,0,1};
    uint32_t pc[4]={GX,GY,GZ,0}; float params[8]; memcpy(params,pc,16);
    params[4]=s->grid.nearPlane; params[5]=s->grid.farPlane; params[6]=params[7]=0;
    isabellCmdBeginColorPass(cmd,&s->lighting,s->lightingFb,W,H,clear);
    isabellCmdBindGraphicsDescriptors(cmd,&s->lighting,0,1,&s->descriptors.set);
    isabellCmdPushConstants(cmd,s->lighting.layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,32,params);
    isabellCmdDrawVertices(cmd,&s->lighting,3,1); isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
}
static IsabellResult readback(IsabellCommandBuffer cmd,void* data) {
    Scene* s=data; const IsabellImageResource* image=isabellGetTransientImage(s->graph,3);
    IsabellBufferImageCopy copy={0}; copy.bufferOffset=s->readback.offset;
    copy.imageSubresource.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    copy.imageSubresource.layerCount=1; copy.imageExtent=(IsabellExtent3D){W,H,1};
    /* The pool buffer is supplied separately through readback data below. */
    extern IsabellBuffer readbackBuffer;
    isabellCmdCopyImageToBuffer(cmd,image->image,ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readbackBuffer,1,&copy);
    IsabellBufferMemoryBarrier b={0}; b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_HOST_READ_BIT;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=readbackBuffer; b.offset=s->readback.offset; b.size=s->readback.size;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&b,0,NULL);
    return ISABELL_SUCCESS;
}
IsabellBuffer readbackBuffer;
static IsabellResult shader(const IsabellGraphicsDevice* d,const char* path,IsabellShaderModule* out) {
    FILE* f=fopen(path,"rb"); if (!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (fseek(f,0,SEEK_END)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long n=ftell(f);
    if (n<20 || n%4 || fseek(f,0,SEEK_SET)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* words=malloc((size_t)n);
    if (!words) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t got=fread(words,1,(size_t)n,f); fclose(f);
    IsabellResult r=got==(size_t)n?isabellLoadShaderSpirv(d,words,got,out):ISABELL_ERROR_INITIALIZATION_FAILED;
    free(words); return r;
}
#define CHECK(x) do { IsabellResult r_=(x); if(r_!=ISABELL_SUCCESS) { fprintf(stderr,"%s: %d\n",#x,r_); goto done; } } while(0)
int main(int argc,char** argv) {
    if (argc!=5) { fprintf(stderr,"Usage: %s post.vert.spv cluster_scene.frag.spv clustered_lighting.frag.spv output.ppm\n",argv[0]); return 1; }
    int status=1; Scene s={0}; IsabellContext context={0}; IsabellPhysicalDevice* adapters=NULL; uint32_t n=0;
    IsabellShaderModule shaders[3]={0}; IsabellBufferResource buffers[3]={{0}};
    IsabellUploadQueue* uploads=NULL; IsabellFrameScheduler* frames=NULL; IsabellBufferPool* host=NULL;
    IsabellGpuTimer timer={0}; int timed=0;
    IsabellSampler sampler=ISABELL_NULL_HANDLE; IsabellClusterRange* ranges=NULL; uint32_t* indices=NULL;
    CHECK(isabellCreateContext(&context,"Isabell clustered offscreen"));
    CHECK(isabellEnumerateAdapters(&context,&n,NULL)); if (!n) goto done;
    adapters=calloc(n,sizeof(*adapters)); if (!adapters) goto done;
    CHECK(isabellEnumerateAdapters(&context,&n,adapters));
    CHECK(isabellCreateGraphicsDevice(adapters[0],&s.device));
    for (int i=0;i<3;i++) CHECK(shader(&s.device,argv[i+1],&shaders[i]));
    s.grid=(IsabellClusterGrid){GX,GY,GZ,0.1f,20.0f,0.9f,1.5f};
    IsabellClusterLight lights[]={{{-2,1,-2,6},{1,0.3f,0.15f,12}},{{2,-1,-2,6},{0.1f,0.4f,1,12}}};
    size_t clusters=isabellClusterCount(s.grid), count=0;
    ranges=calloc(clusters,sizeof(*ranges)); if (!ranges) goto done;
    if (!isabellBuildLightClusters(s.grid,lights,2,ranges,clusters,NULL,0,&count) || !count) goto done;
    indices=malloc(count*sizeof(*indices)); if (!indices) goto done;
    if (!isabellBuildLightClusters(s.grid,lights,2,ranges,clusters,indices,count,&count)) goto done;
    size_t sizes[3]={clusters*sizeof(*ranges),count*sizeof(*indices),sizeof(lights)};
    const void* data[3]={ranges,indices,lights};
    CHECK(isabellCreateUploadQueue(adapters[0],&s.device,3,65536,&uploads));
    for (int i=0;i<3;i++) {
        CHECK(isabellCreateBufferResource(adapters[0],&s.device,sizes[i],ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT|ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,NULL,&buffers[i]));
        CHECK(isabellQueueBufferUpload(uploads,buffers[i].buffer,0,data[i],sizes[i],ISABELL_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,ISABELL_ACCESS_SHADER_READ_BIT));
    }
    CHECK(isabellFlushUploads(uploads,UINT64_MAX));
    IsabellTransientImageDesc images[4]={{W,H,ISABELL_FORMAT_R16G16B16A16_SFLOAT},{W,H,ISABELL_FORMAT_R16G16B16A16_SFLOAT},
        {W,H,ISABELL_FORMAT_R16G16B16A16_SFLOAT},{W,H,ISABELL_FORMAT_R8G8B8A8_UNORM}};
    IsabellGraphImageUse a[]={{0,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR},{1,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR},{2,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR}};
    IsabellGraphImageUse b[]={{0,ISABELL_GRAPH_SAMPLED,ISABELL_GRAPH_SAMPLED},{1,ISABELL_GRAPH_SAMPLED,ISABELL_GRAPH_SAMPLED},
        {2,ISABELL_GRAPH_SAMPLED,ISABELL_GRAPH_SAMPLED},{3,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_COLOR}};
    IsabellGraphImageUse c[]={{3,ISABELL_GRAPH_COPY_SRC,ISABELL_GRAPH_COPY_SRC}};
    IsabellImagePass passes[]={{{0,geometry,&s},3,a},{{0,lighting,&s},4,b},{{0,readback,&s},1,c}};
    CHECK(isabellCreateTransientGraph(adapters[0],&s.device,images,4,passes,3,64*1024*1024,&s.graph));
    IsabellDescriptorSetLayoutBinding bindings[6];
    for (uint32_t i=0;i<6;i++) bindings[i]=(IsabellDescriptorSetLayoutBinding){i,i<3?ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    CHECK(isabellCreateDescriptorResource(&s.device,bindings,6,&s.descriptors));
    CHECK(isabellCreateSamplerResource(&s.device,ISABELL_FILTER_NEAREST,&sampler));
    for (uint32_t i=0;i<3;i++) {
        isabellWriteTextureDescriptor(&s.device,s.descriptors.set,i,isabellGetTransientImage(s.graph,i)->view,sampler);
        isabellWriteBufferDescriptor(&s.device,s.descriptors.set,i+3,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,buffers[i].buffer,0,sizes[i]);
    }
    IsabellFormat extra[]={images[1].format,images[2].format};
    IsabellGraphicsPipelineDesc desc={0};
    desc.vertexShader=shaders[0]; desc.fragmentShader=shaders[1]; desc.colorFormat=images[0].format;
    desc.finalLayout=ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; desc.extraColorCount=2; desc.extraColorFormats=extra;
    CHECK(isabellCreateGraphicsPipelineResource(&s.device,&desc,&s.geometry));
    IsabellImageView views[]={isabellGetTransientImage(s.graph,0)->view,isabellGetTransientImage(s.graph,1)->view,isabellGetTransientImage(s.graph,2)->view};
    CHECK(isabellCreateMultiColorFramebuffer(&s.device,&s.geometry,views,3,W,H,&s.geometryFb));
    IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,32};
    memset(&desc,0,sizeof(desc)); desc.vertexShader=shaders[0]; desc.fragmentShader=shaders[2];
    desc.colorFormat=images[3].format; desc.finalLayout=ISABELL_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    desc.setLayoutCount=1; desc.setLayouts=&s.descriptors.layout; desc.pushConstantCount=1; desc.pushConstants=&pc;
    CHECK(isabellCreateGraphicsPipelineResource(&s.device,&desc,&s.lighting));
    CHECK(isabellCreateColorFramebuffer(&s.device,&s.lighting,isabellGetTransientImage(s.graph,3)->view,W,H,&s.lightingFb));
    CHECK(isabellCreateBufferPool(adapters[0],&s.device,W*H*4,ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,&host));
    CHECK(isabellAllocatePoolSlice(host,W*H*4,4,&s.readback)); readbackBuffer=isabellGetPoolBuffer(host);
    CHECK(isabellCreateFrameScheduler(adapters[0],&s.device,1,0,0,&frames));
    IsabellCommandBuffer cmd; uint32_t frame;
    timed=isabellCreateGpuTimer(adapters[0],&s.device,&timer)==ISABELL_SUCCESS;
    CHECK(isabellBeginFrame(frames,UINT64_MAX,&cmd,&frame));
    if (timed) isabellCmdBeginGpuTimer(cmd,&timer);
    CHECK(isabellRecordTransientGraph(cmd,s.graph));
    if (timed) isabellCmdEndGpuTimer(cmd,&timer);
    CHECK(isabellSubmitFrame(frames,NULL));
    CHECK(isabellWaitFrameSlot(frames,frame,UINT64_MAX));
    double gpuMs=0;
    if (timed && isabellReadGpuTimer(&s.device,&timer,&gpuMs)==ISABELL_SUCCESS)
        printf("GPU graph time: %.3f ms\n",gpuMs);
    FILE* file=fopen(argv[4],"wb"); if (!file) goto done;
    fprintf(file,"P6\n%d %d\n255\n",W,H);
    const unsigned char* pixels=s.readback.mapped;
    for (int i=0;i<W*H;i++) fwrite(pixels+i*4,1,3,file);
    if (fclose(file)) goto done;
    printf("Rendered %dx%d, %u transient images, %llu bytes, %zu clusters, %zu light indices\n",
        W,H,isabellTransientGraphSlots(s.graph),(unsigned long long)isabellTransientGraphBytes(s.graph),clusters,count);
    status=0;
done:
    if (s.device.handle) isabellDeviceWaitIdle(s.device.handle);
    isabellDestroyGpuTimer(&s.device,&timer);
    isabellDestroyFrameScheduler(frames); isabellDestroyUploadQueue(uploads);
    isabellDestroyColorFramebuffer(&s.device,s.geometryFb); isabellDestroyColorFramebuffer(&s.device,s.lightingFb);
    isabellDestroyGraphicsPipelineResource(&s.device,&s.geometry); isabellDestroyGraphicsPipelineResource(&s.device,&s.lighting);
    isabellDestroyDescriptorResource(&s.device,&s.descriptors); isabellDestroySamplerResource(&s.device,sampler);
    isabellDestroyTransientGraph(s.graph); isabellDestroyBufferPool(host);
    for (int i=0;i<3;i++) { isabellDestroyBufferResource(&s.device,&buffers[i]); isabellReleaseShader(&s.device,shaders[i]); }
    isabellDestroyGraphicsDevice(&s.device); isabellDestroyContext(&context);
    free(indices); free(ranges); free(adapters); return status;
}
