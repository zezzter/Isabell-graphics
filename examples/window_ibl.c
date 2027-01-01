#include "isabell_window.h"
#include "isabell_pbr.h"
#include "isabell_ibl.h"
#include <math.h>
#include "isabell_scene.h"
#include "isabell_images.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct Vertex { float position[3],normal[3]; } Vertex;
static const Vertex vertices[]={
    {{-1,-1,1},{0,0,1}},{{1,-1,1},{0,0,1}},{{1,1,1},{0,0,1}},{{-1,1,1},{0,0,1}},
    {{1,-1,-1},{0,0,-1}},{{-1,-1,-1},{0,0,-1}},{{-1,1,-1},{0,0,-1}},{{1,1,-1},{0,0,-1}},
    {{1,-1,1},{1,0,0}},{{1,-1,-1},{1,0,0}},{{1,1,-1},{1,0,0}},{{1,1,1},{1,0,0}},
    {{-1,-1,-1},{-1,0,0}},{{-1,-1,1},{-1,0,0}},{{-1,1,1},{-1,0,0}},{{-1,1,-1},{-1,0,0}},
    {{-1,1,1},{0,1,0}},{{1,1,1},{0,1,0}},{{1,1,-1},{0,1,0}},{{-1,1,-1},{0,1,0}},
    {{-1,-1,-1},{0,-1,0}},{{1,-1,-1},{0,-1,0}},{{1,-1,1},{0,-1,0}},{{-1,-1,1},{0,-1,0}}
};
static const uint16_t indices[]={
    0,1,2,2,3,0,4,5,6,6,7,4,8,9,10,10,11,8,12,13,14,14,15,12,16,17,18,18,19,16,20,21,22,22,23,20
};

typedef struct Demo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule vertex,fragment;
    IsabellBufferResource vertices,indices;
    IsabellPbrMaterial materials[3];
    IsabellEnvironment environment;
    IsabellDescriptorResource ibl[3];
    IsabellGraphicsPipeline pipeline;
    IsabellFramebuffer* frames;
    IsabellImageResource* depths;
    uint32_t count;
    float angle;
} Demo;
static void release_frames(void* data) {
    Demo* d=data;
    for (uint32_t i=0;i<d->count;i++) {
        if (d->frames) isabellDestroyColorFramebuffer(d->device,d->frames[i]);
        if (d->depths) isabellDestroyImageResource(d->device,&d->depths[i]);
    }
    free(d->frames); free(d->depths); d->frames=NULL; d->depths=NULL; d->count=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->pipeline);
}
static IsabellResult record(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    Demo* d=data; IsabellWindowImages images;
    IsabellResult r=isabellGetWindowImages(d->window,&images);
    if (r!=ISABELL_SUCCESS || index>=images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!d->frames) {
        IsabellVertexInputBindingDescription binding={0,sizeof(Vertex),ISABELL_VERTEX_INPUT_RATE_VERTEX};
        IsabellVertexInputAttributeDescription attrs[2]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)},
            {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)}};
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,2*sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->vertex; desc.fragmentShader=d->fragment;
        desc.colorFormat=images.format; desc.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=2; desc.attributes=attrs;
        desc.setLayoutCount=1; desc.setLayouts=&d->ibl[0].layout;
        desc.pushConstantCount=1; desc.pushConstants=&pc;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->pipeline);
        if (r!=ISABELL_SUCCESS) return r;
        d->count=images.count;
        d->frames=calloc(d->count,sizeof(*d->frames)); d->depths=calloc(d->count,sizeof(*d->depths));
        if (!d->frames || !d->depths) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        for (uint32_t i=0;i<d->count;i++) {
            r=isabellCreateDepthImage(d->physical,d->device,images.extent.width,images.extent.height,ISABELL_FORMAT_D32_SFLOAT,&d->depths[i]);
            if (r==ISABELL_SUCCESS) r=isabellCreateDepthFramebuffer(d->device,&d->pipeline,images.views[i],
                d->depths[i].view,images.extent.width,images.extent.height,&d->frames[i]);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        }
    }
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,0,6},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)images.extent.width/images.extent.height,0.1f,100);
    IsabellMat4 vp=isabellMatMultiply(proj,view);
    const float clear[4]={0.025f,0.035f,0.06f,1};
    isabellCmdBeginColorPass(cmd,&d->pipeline,d->frames[index],images.extent.width,images.extent.height,clear);
    isabellCmdBindMesh(cmd,d->vertices.buffer,0,d->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    for (int i=0;i<3;i++) {
        IsabellMat4 translate=isabellMatIdentity(), scale=isabellMatIdentity();
        translate.m[12]=(i-1)*2.0f; scale.m[0]=scale.m[5]=scale.m[10]=0.7f;
        IsabellMat4 model=isabellMatMultiply(translate,isabellMatMultiply(isabellMatRotationY(d->angle),scale));
        IsabellMat4 mvp=isabellMatMultiply(vp,model);
        isabellCmdBindGraphicsDescriptors(cmd,&d->pipeline,0,1,&d->ibl[i].set);
        isabellCmdSceneConstants(cmd,&d->pipeline,&mvp,&model);
        isabellCmdDrawIndexedMesh(cmd,36);
    }
    isabellCmdEndColorPass(cmd); d->angle+=0.012f; return ISABELL_SUCCESS;
}
static IsabellResult load_shader(const IsabellGraphicsDevice* d,const char* path,IsabellShaderModule* out) {
    FILE* f=fopen(path,"rb"); if (!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (fseek(f,0,SEEK_END)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long size=ftell(f);
    if (size<20 || size%4 || fseek(f,0,SEEK_SET)) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* bytes=malloc((size_t)size);
    if (!bytes) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t n=fread(bytes,1,(size_t)size,f); fclose(f);
    IsabellResult r=n==(size_t)size?isabellLoadShaderSpirv(d,bytes,n,out):ISABELL_ERROR_INITIALIZATION_FAILED;
    free(bytes); return r;
}

int main(int argc,char** argv) {
    if (argc<3) { fprintf(stderr,"Usage: %s pbr.vert.spv pbr.frag.spv [frames]\n",argv[0]); return 1; }
    Demo d={0};
    IsabellResult r=isabellCreateWindow("Isabell PBR",1000,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) { d.device=images.device; d.physical=images.physical; }
    if (r==ISABELL_SUCCESS) r=load_shader(d.device,argv[1],&d.vertex);
    if (r==ISABELL_SUCCESS) r=load_shader(d.device,argv[2],&d.fragment);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(vertices),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&d.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(indices),ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&d.indices);
    float sky[64*32*4];
    for (int y=0;y<32;y++) for (int x=0;x<64;x++) {
        float t=(float)y/31, sun=expf(-((x-23.0f)*(x-23.0f)+(y-9.0f)*(y-9.0f))/8.0f);
        float* p=&sky[(y*64+x)*4];
        p[0]=0.15f+0.35f*(1-t)+8*sun; p[1]=0.18f+0.5f*(1-t)+6*sun;
        p[2]=0.22f+0.8f*(1-t)+3*sun; p[3]=1;
    }
    if (r==ISABELL_SUCCESS) r=isabellCreateEnvironment(d.physical,d.device,64,32,sky,64,&d.environment);
    for (int i=0;i<3 && r==ISABELL_SUCCESS;i++) {
        IsabellPbrParams params={{0.6f,0.24f,0.07f,1},{i==1?1.0f:0.0f,0.15f+i*0.35f,1.0f,0},
            {0.5f,0.8f,1,4},{0,0,6,0}};
        r=isabellCreatePbrMaterial(d.physical,d.device,&params,&d.materials[i]);
        if (r==ISABELL_SUCCESS) r=isabellCreateIblDescriptors(d.device,&d.materials[i],&d.environment,&d.ibl[i]);
    }
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>3?(unsigned)strtoul(argv[3],NULL,10):0,frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record,&d);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        for (int i=0;i<3;i++) {
            isabellDestroyDescriptorResource(d.device,&d.ibl[i]);
            isabellDestroyPbrMaterial(d.device,&d.materials[i]);
        }
        isabellDestroyEnvironment(d.device,&d.environment);
        isabellDestroyBufferResource(d.device,&d.vertices); isabellDestroyBufferResource(d.device,&d.indices);
        isabellReleaseShader(d.device,d.vertex); isabellReleaseShader(d.device,d.fragment);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"PBR failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
