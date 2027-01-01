#include "isabell_motion.h"
#include "isabell_occlusion.h"
#include "isabell_resources.h"
#include "isabell_pool.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(expr) do { IsabellResult r_=(expr); if(r_!=ISABELL_SUCCESS) { fprintf(stderr,"%s: %d\n",#expr,r_); goto done; } } while(0)
static IsabellResult load(const IsabellGraphicsDevice* d,const char* path,IsabellShaderModule* out) {
    FILE* f=fopen(path,"rb"); if(!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if(fseek(f,0,SEEK_END)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long n=ftell(f);
    if(n<20 || n%4 || fseek(f,0,SEEK_SET)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* w=malloc((size_t)n);
    if(!w) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t read=fread(w,1,(size_t)n,f); fclose(f);
    IsabellResult r=read==(size_t)n?isabellLoadShaderSpirv(d,w,read,out):ISABELL_ERROR_INITIALIZATION_FAILED;
    free(w); return r;
}
int main(int argc,char** argv) {
    if(argc!=3) { fprintf(stderr,"Pass motion.vert.spv motion.frag.spv\n"); return 1; }
    int result=1; IsabellContext ctx={0}; IsabellGraphicsDevice d={0};
    IsabellPhysicalDevice physical=NULL; IsabellShaderModule vs=0,fs=0;
    IsabellGraphicsPipeline pipe={0},proxy={0}; IsabellRenderTarget target={0};
    IsabellOcclusionQueries queries={0}; IsabellCommands cmd={0};
    IsabellBufferResource vertices={0}; IsabellBufferPool* pool=NULL; IsabellBufferSlice slice={0};
    CHECK(isabellCreateContext(&ctx,"Visibility test"));
    uint32_t n=1; IsabellResult e=isabellEnumerateAdapters(&ctx,&n,&physical);
    if((e!=ISABELL_SUCCESS && e!=ISABELL_INCOMPLETE) || !n) goto done;
    CHECK(isabellCreateGraphicsDevice(physical,&d));
    CHECK(load(&d,argv[1],&vs)); CHECK(load(&d,argv[2],&fs));
    IsabellVertexInputBindingDescription binding={0,3*sizeof(float),ISABELL_VERTEX_INPUT_RATE_VERTEX};
    IsabellVertexInputAttributeDescription attrs[2]={{0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,0},
        {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,0}};
    IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,128};
    IsabellGraphicsPipelineDesc desc={0}; desc.vertexShader=vs; desc.fragmentShader=fs;
    desc.colorFormat=ISABELL_FORMAT_R16G16_SFLOAT; desc.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
    desc.finalLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=2; desc.attributes=attrs;
    desc.pushConstantCount=1; desc.pushConstants=&pc;
    CHECK(isabellCreateGraphicsPipelineResource(&d,&desc,&pipe));
    desc.disableDepthWrite=1; desc.disableColorWrite=1;
    CHECK(isabellCreateGraphicsPipelineResource(&d,&desc,&proxy));
    CHECK(isabellCreateMotionTarget(physical,&d,&pipe,64,64,&target));
    CHECK(isabellCreateOcclusionQueries(&d,2,&queries));
    const float positions[][3]={
        {-.9f,-.9f,.2f},{.9f,-.9f,.2f},{0,.9f,.2f},
        {-.1f,-.1f,.8f},{.1f,-.1f,.8f},{0,.1f,.8f},
        {.65f,.65f,.8f},{.9f,.65f,.8f},{.8f,.9f,.8f}};
    CHECK(isabellCreateBufferResource(physical,&d,sizeof(positions),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,positions,&vertices));
    CHECK(isabellCreateBufferPool(physical,&d,64*64*4,ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,&pool));
    CHECK(isabellAllocatePoolSlice(pool,64*64*4,4,&slice));
    CHECK(isabellCreateCommands(&d,&cmd)); CHECK(isabellBeginCommands(&cmd));
    isabellCmdResetOcclusionQueries(cmd.buffer,&queries,1);
    const float clear[]={0,0,0,0};
    isabellCmdBeginColorPass(cmd.buffer,&pipe,target.framebuffer,64,64,clear);
    IsabellDeviceSize offset=0;
    isabellCmdBindVertexBuffers(cmd.buffer,0,1,&vertices.buffer,&offset);
    IsabellMat4 current=isabellMatIdentity(),previous=current; previous.m[12]=.2f;
    isabellCmdMotionConstants(cmd.buffer,&pipe,&current,&previous);
    isabellCmdDraw(cmd.buffer,3,1,0,0);
    isabellCmdBindPipeline(cmd.buffer,ISABELL_PIPELINE_BIND_POINT_GRAPHICS,proxy.pipeline);
    isabellCmdMotionConstants(cmd.buffer,&proxy,&current,&current);
    for(uint32_t i=0;i<2;i++) {
        isabellCmdBeginOcclusionQuery(cmd.buffer,&queries,i);
        isabellCmdDraw(cmd.buffer,3,1,3+i*3,0);
        isabellCmdEndOcclusionQuery(cmd.buffer,&queries,i);
    }
    isabellCmdEndColorPass(cmd.buffer);
    IsabellImageMemoryBarrier image={0}; image.sType=ISABELL_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    image.srcAccessMask=ISABELL_ACCESS_MEMORY_WRITE_BIT; image.dstAccessMask=ISABELL_ACCESS_TRANSFER_READ_BIT;
    image.oldLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; image.newLayout=ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    image.srcQueueFamilyIndex=image.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    image.image=target.color.image; image.subresourceRange.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    image.subresourceRange.levelCount=image.subresourceRange.layerCount=1;
    isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&image);
    IsabellBufferImageCopy copy={0}; copy.bufferOffset=slice.offset;
    copy.imageSubresource.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT; copy.imageSubresource.layerCount=1;
    copy.imageExtent.width=copy.imageExtent.height=64; copy.imageExtent.depth=1;
    isabellCmdCopyImageToBuffer(cmd.buffer,target.color.image,ISABELL_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,isabellGetPoolBuffer(pool),1,&copy);
    IsabellBufferMemoryBarrier b={0}; b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    b.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_HOST_READ_BIT;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    b.buffer=isabellGetPoolBuffer(pool); b.offset=slice.offset; b.size=slice.size;
    isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&b,0,NULL);
    CHECK(isabellEndCommands(&cmd)); CHECK(isabellSubmitCommands(&d,&cmd));
    uint8_t visible[2]; CHECK(isabellReadOcclusion(&d,&queries,1,visible,2));
    if(visible[0] || !visible[1]) { fprintf(stderr,"Unexpected occlusion: %d %d\n",visible[0],visible[1]); goto done; }
    CHECK(isabellReadOcclusion(&d,&queries,2,visible,2));
    if(!visible[0] || !visible[1]) goto done;
    const uint16_t* pixels=slice.mapped; int nonzero=0;
    for(int i=0;i<64*64*2;i++) if(pixels[i]) {nonzero=1;break;}
    if(!nonzero) { fprintf(stderr,"Motion readback was zero\n"); goto done; }
    puts("GPU motion and occlusion readback passed"); result=0;
done:
    if(d.handle) {
        isabellDeviceWaitIdle(d.handle); isabellDestroyCommands(&d,&cmd);
        isabellDestroyBufferPool(pool); isabellDestroyBufferResource(&d,&vertices);
        isabellDestroyOcclusionQueries(&d,&queries); isabellDestroyRenderTarget(&d,&target);
        isabellDestroyGraphicsPipelineResource(&d,&proxy); isabellDestroyGraphicsPipelineResource(&d,&pipe);
        isabellReleaseShader(&d,vs); isabellReleaseShader(&d,fs); isabellDestroyGraphicsDevice(&d);
    }
    isabellDestroyContext(&ctx); return result;
}
