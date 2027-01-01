#include "isabell_window.h"
#include "isabell_particles.h"
#include "isabell_descriptors.h"
#include "isabell_resources.h"
#include <stdio.h>
#include <stdlib.h>

enum { PARTICLES=16384 };
typedef struct Demo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule shaders[3];
    IsabellBufferResource buffers[2];
    IsabellDescriptorResource computeSets[2],drawSets[2];
    IsabellComputePipeline compute;
    IsabellGraphicsPipeline graphics;
    IsabellFramebuffer* frames;
    uint32_t frameCount,frame;
} Demo;
static void release_frames(void* data) {
    Demo* d=data;
    for(uint32_t i=0;i<d->frameCount;i++) isabellDestroyColorFramebuffer(d->device,d->frames[i]);
    free(d->frames); d->frames=NULL; d->frameCount=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->graphics);
}
static IsabellResult record(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    Demo* d=data; IsabellWindowImages w;
    IsabellResult r=isabellGetWindowImages(d->window,&w);
    if(r!=ISABELL_SUCCESS || index>=w.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if(!d->frames) {
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->shaders[1]; desc.fragmentShader=d->shaders[2];
        desc.colorFormat=w.format; desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.blendMode=ISABELL_BLEND_ADDITIVE;
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,80};
        desc.pushConstantCount=1; desc.pushConstants=&pc;
        desc.setLayoutCount=1; desc.setLayouts=&d->drawSets[0].layout;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->graphics);
        if(r!=ISABELL_SUCCESS) return r;
        d->frames=calloc(w.count,sizeof(*d->frames));
        if(!d->frames) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        d->frameCount=w.count;
        for(uint32_t i=0;i<w.count;i++) {
            r=isabellCreateColorFramebuffer(d->device,&d->graphics,w.views[i],w.extent.width,w.extent.height,&d->frames[i]);
            if(r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        }
    }
    uint32_t next=(d->frame+1)&1u;
    IsabellParticleStep step={{0,-1,0,2.5f},{0,-2,0,3.5f},PARTICLES,d->frame,1.0f/60.0f,1.8f};
    r=isabellCmdStepParticles(cmd,&d->compute,d->computeSets[d->frame&1u].set,d->buffers[next].buffer,&step);
    if(r!=ISABELL_SUCCESS) return r;
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,1,7},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)w.extent.width/w.extent.height,0.1f,100);
    IsabellMat4 vp=isabellMatMultiply(proj,view);
    const float clear[4]={0.008f,0.012f,0.025f,1};
    isabellCmdBeginColorPass(cmd,&d->graphics,d->frames[index],w.extent.width,w.extent.height,clear);
    isabellCmdDrawParticles(cmd,&d->graphics,d->drawSets[next].set,&vp,0.018f,PARTICLES);
    isabellCmdEndColorPass(cmd); d->frame++; return ISABELL_SUCCESS;
}
static IsabellResult load(const IsabellGraphicsDevice* d,const char* path,IsabellShaderModule* out) {
    FILE* f=fopen(path,"rb"); if(!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if(fseek(f,0,SEEK_END)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long n=ftell(f);
    if(n<20 || n%4 || fseek(f,0,SEEK_SET)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* words=malloc((size_t)n);
    if(!words) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t read=fread(words,1,(size_t)n,f); fclose(f);
    IsabellResult r=read==(size_t)n?isabellLoadShaderSpirv(d,words,read,out):ISABELL_ERROR_INITIALIZATION_FAILED;
    free(words); return r;
}
int main(int argc,char** argv) {
    if(argc<4) { fprintf(stderr,"Usage: %s particles.comp.spv particles.vert.spv particles.frag.spv [frames]\n",argv[0]); return 1; }
    Demo d={0}; IsabellResult r=isabellCreateWindow("Isabell GPU particles",900,600,&d.window);
    if(r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages w;
    r=isabellGetWindowImages(d.window,&w);
    if(r==ISABELL_SUCCESS) { d.device=w.device; d.physical=w.physical; }
    for(int i=0;i<3 && r==ISABELL_SUCCESS;i++) r=load(d.device,argv[i+1],&d.shaders[i]);
    IsabellParticle* zero=calloc(PARTICLES,sizeof(*zero));
    if(!zero) r=ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    for(int i=0;i<2 && r==ISABELL_SUCCESS;i++)
        r=isabellCreateBufferResource(d.physical,d.device,PARTICLES*sizeof(*zero),ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT,zero,&d.buffers[i]);
    free(zero);
    IsabellDescriptorSetLayoutBinding cb[2]={{0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL},
        {1,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL}};
    IsabellDescriptorSetLayoutBinding vb={0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_VERTEX_BIT,NULL};
    for(int i=0;i<2 && r==ISABELL_SUCCESS;i++) {
        r=isabellCreateDescriptorResource(d.device,cb,2,&d.computeSets[i]);
        if(r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d.device,&vb,1,&d.drawSets[i]);
        if(r==ISABELL_SUCCESS) {
            isabellWriteBufferDescriptor(d.device,d.computeSets[i].set,0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.buffers[i].buffer,0,d.buffers[i].size);
            isabellWriteBufferDescriptor(d.device,d.computeSets[i].set,1,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.buffers[i^1].buffer,0,d.buffers[i^1].size);
            isabellWriteBufferDescriptor(d.device,d.drawSets[i].set,0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.buffers[i].buffer,0,d.buffers[i].size);
        }
    }
    if(r==ISABELL_SUCCESS) {
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_COMPUTE_BIT,0,48};
        IsabellComputeDesc desc={0}; desc.shader=d.shaders[0]; desc.setLayoutCount=1;
        desc.setLayouts=&d.computeSets[0].layout; desc.pushConstantCount=1; desc.pushConstants=&pc;
        r=isabellCreateComputePipelineResource(d.physical,d.device,&desc,&d.compute);
    }
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>4?(unsigned)strtoul(argv[4],NULL,10):0,frames=0;
    while(r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record,&d);
        if(r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) {r=ISABELL_SUCCESS;continue;}
        if(limit && ++frames>=limit) break;
    }
    if(d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        isabellDestroyComputePipelineResource(d.device,&d.compute);
        for(int i=0;i<2;i++) {
            isabellDestroyDescriptorResource(d.device,&d.computeSets[i]);
            isabellDestroyDescriptorResource(d.device,&d.drawSets[i]);
            isabellDestroyBufferResource(d.device,&d.buffers[i]);
        }
        for(int i=0;i<3;i++) isabellReleaseShader(d.device,d.shaders[i]);
    }
    isabellDestroyWindow(d.window);
    if(r!=ISABELL_SUCCESS) fprintf(stderr,"Particle demo failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
