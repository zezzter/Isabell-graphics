#include "isabell_advanced.h"
#include "isabell_skinning.h"
#include "isabell_streaming.h"
#include "isabell_resources.h"
#include "isabell_pool.h"
#include "isabell_reflection.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define CHECK(expr) do { IsabellResult r_=(expr); if(r_!=ISABELL_SUCCESS) { fprintf(stderr,"%s failed: %d\n",#expr,r_); goto done; } } while(0)
int main(int argc,char** argv) {
    if(argc!=2) { fprintf(stderr,"Pass skinning.comp.spv\n"); return 1; }
    int result=1;
    IsabellContext ctx={0}; IsabellGraphicsDevice d={0}; IsabellAdvancedDevice adv={0};
    IsabellPhysicalDevice physical=NULL; IsabellBufferResource buffers[3]={{0}};
    IsabellDescriptorResource ds={0}; IsabellComputePipeline pipeline={0};
    IsabellShaderModule shader=ISABELL_NULL_HANDLE; IsabellCommands cmd={0};
    IsabellBufferPool* pool=NULL; IsabellBufferSlice slice={0};
    IsabellStreamTexture stream={0}; uint32_t* words=NULL; FILE* file=NULL;
    CHECK(isabellCreateContext12(&ctx,"Isabell GPU features test"));
    uint32_t count=1;
    IsabellResult er=isabellEnumerateAdapters(&ctx,&count,&physical);
    if ((er!=ISABELL_SUCCESS && er!=ISABELL_INCOMPLETE) || !count) goto done;
    CHECK(isabellCreateGraphicsDevice(physical,&d));
    file=fopen(argv[1],"rb"); if(!file || fseek(file,0,SEEK_END)) goto done;
    long len=ftell(file); if(len<20 || len%4 || fseek(file,0,SEEK_SET)) goto done;
    words=malloc((size_t)len); if(!words || fread(words,1,(size_t)len,file)!=(size_t)len) goto done;
    fclose(file); file=NULL;
    IsabellReflectedBinding reflected[8]; count=8;
    CHECK(isabellReflectBindings(words,(size_t)len/4,reflected,&count));
    if(count!=3) goto done;
    for(uint32_t i=0;i<count;i++) if(reflected[i].type!=ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
        reflected[i].stages!=ISABELL_SHADER_STAGE_COMPUTE_BIT) goto done;
    CHECK(isabellLoadShaderSpirv(&d,words,(size_t)len,&shader));
    IsabellSkinVertex v={{1,2,3,1},{0,1,0,0},{0,0,0,0},{1,0,0,0}};
    float joint[16]={1,0,0,0,0,1,0,0,0,0,1,0,4,0,0,1};
    CHECK(isabellCreateBufferResource(physical,&d,sizeof(v),ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT,&v,&buffers[0]));
    CHECK(isabellCreateBufferResource(physical,&d,sizeof(joint),ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT,joint,&buffers[1]));
    CHECK(isabellCreateBufferResource(physical,&d,sizeof(IsabellSkinnedVertex),
        ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT|ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT|ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT,NULL,&buffers[2]));
    IsabellDescriptorSetLayoutBinding bindings[3];
    for(uint32_t i=0;i<3;i++) bindings[i]=(IsabellDescriptorSetLayoutBinding){i,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL};
    CHECK(isabellCreateDescriptorResource(&d,bindings,3,&ds));
    for(uint32_t i=0;i<3;i++) isabellWriteBufferDescriptor(&d,ds.set,i,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,buffers[i].buffer,0,buffers[i].size);
    IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_COMPUTE_BIT,0,4};
    IsabellComputeDesc desc={0}; desc.shader=shader; desc.setLayoutCount=1; desc.setLayouts=&ds.layout;
    desc.pushConstantCount=1; desc.pushConstants=&pc;
    CHECK(isabellCreateComputePipelineResource(physical,&d,&desc,&pipeline));
    CHECK(isabellCreateBufferPool(physical,&d,256,ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,&pool));
    CHECK(isabellAllocatePoolSlice(pool,sizeof(IsabellSkinnedVertex),4,&slice));
    CHECK(isabellCreateCommands(&d,&cmd)); CHECK(isabellBeginCommands(&cmd));
    CHECK(isabellCmdSkinVertices(cmd.buffer,&pipeline,ds.set,buffers[2].buffer,buffers[2].size,1));
    IsabellBufferMemoryBarrier bar={0}; bar.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    bar.srcAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT; bar.dstAccessMask=ISABELL_ACCESS_TRANSFER_READ_BIT;
    bar.srcQueueFamilyIndex=bar.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    bar.buffer=buffers[2].buffer; bar.size=buffers[2].size;
    isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,1,&bar,0,NULL);
    IsabellBufferCopy copy={0,slice.offset,sizeof(IsabellSkinnedVertex)};
    isabellCmdCopyBuffer(cmd.buffer,buffers[2].buffer,isabellGetPoolBuffer(pool),1,&copy);
    bar.buffer=isabellGetPoolBuffer(pool); bar.offset=slice.offset;
    bar.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; bar.dstAccessMask=ISABELL_ACCESS_HOST_READ_BIT;
    isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_HOST_BIT,0,0,NULL,1,&bar,0,NULL);
    CHECK(isabellEndCommands(&cmd)); CHECK(isabellSubmitCommands(&d,&cmd));
    IsabellSkinnedVertex output; memcpy(&output,slice.mapped,sizeof(output));
    if(fabsf(output.position[0]-5)>0.001f || fabsf(output.normal[1]-1)>0.001f) goto done;
    CHECK(isabellCreateStreamTexture(physical,&d,4,4,&stream));
    uint32_t pixels[16]={0};
    for(int i=0;i<3;i++) CHECK(isabellStreamNextMip(physical,&d,&stream,pixels,(size_t)(1u<<(2*i))*4));
    if(stream.firstResident!=0) goto done;
    er=isabellCreateAdvancedDevice(physical,0,1,&adv);
    if(er==ISABELL_SUCCESS) {
        IsabellDescriptorResource table={0};
        CHECK(isabellCreateBindlessTextures(&adv,8,&table));
        isabellDestroyDescriptorResource(&adv.graphics,&table);
        IsabellCommands cc={0}; CHECK(isabellCreateComputeCommands(&adv,&cc));
        CHECK(isabellBeginCommands(&cc)); CHECK(isabellEndCommands(&cc));
        IsabellFenceCreateInfo fi={0}; fi.sType=ISABELL_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        IsabellFence fence=ISABELL_NULL_HANDLE;
        CHECK(isabellCreateFence(adv.graphics.handle,&fi,NULL,&fence));
        CHECK(isabellSubmitCompute(&adv,cc.buffer,ISABELL_NULL_HANDLE,fence));
        CHECK(isabellWaitForFences(adv.graphics.handle,1,&fence,ISABELL_TRUE,UINT64_MAX));
        isabellDestroyFence(adv.graphics.handle,fence,NULL);
        isabellDestroyCommands(&adv.graphics,&cc);
        printf("Bindless enabled, separate compute: %d\n",adv.separateCompute);
    } else printf("Bindless unavailable on this adapter (%d)\n",er);
    puts("GPU skinning, mip streaming and reflection passed"); result=0;
done:
    if(file) fclose(file); free(words);
    if(adv.graphics.handle) isabellDestroyAdvancedDevice(&adv);
    if(d.handle) {
        isabellDeviceWaitIdle(d.handle);
        isabellDestroyStreamTexture(&d,&stream); isabellDestroyCommands(&d,&cmd);
        isabellDestroyBufferPool(pool); isabellDestroyComputePipelineResource(&d,&pipeline);
        isabellDestroyDescriptorResource(&d,&ds); isabellReleaseShader(&d,shader);
        for(int i=0;i<3;i++) isabellDestroyBufferResource(&d,&buffers[i]);
        isabellDestroyGraphicsDevice(&d);
    }
    isabellDestroyContext(&ctx); return result;
}
