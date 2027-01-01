#include "isabell_window.h"
#include "isabell_pbr_maps.h"
#include "isabell_scene.h"
#include "isabell_images.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct Vertex { float position[3],normal[3],uv[2]; } Vertex;
static Vertex vertices[]={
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
    IsabellMappedPbr materials[3];
    IsabellImageResource maps[3];
    IsabellSampler sampler;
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
        IsabellVertexInputAttributeDescription attrs[3]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)},
            {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)},
            {2,0,ISABELL_FORMAT_R32G32_SFLOAT,offsetof(Vertex,uv)}};
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,2*sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->vertex; desc.fragmentShader=d->fragment;
        desc.colorFormat=images.format; desc.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=3; desc.attributes=attrs;
        desc.setLayoutCount=1; desc.setLayouts=&d->materials[0].descriptors.layout;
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
        isabellCmdBindMappedPbr(cmd,&d->pipeline,&d->materials[i]);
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
    IsabellResult r=isabellCreateWindow("Isabell mapped PBR",1000,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) { d.device=images.device; d.physical=images.physical; }
    if (r==ISABELL_SUCCESS) r=load_shader(d.device,argv[1],&d.vertex);
    if (r==ISABELL_SUCCESS) r=load_shader(d.device,argv[2],&d.fragment);
    for (unsigned i=0;i<sizeof(vertices)/sizeof(vertices[0]);i++) {
        Vertex* v=&vertices[i];
        unsigned axis= v->normal[0]!=0?0:v->normal[1]!=0?1:2;
        v->uv[0]=(v->position[(axis+1)%3]+1)*0.5f;
        v->uv[1]=(v->position[(axis+2)%3]+1)*0.5f;
    }
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(vertices),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&d.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(indices),ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&d.indices);
    unsigned char pixels[3][16*16*4];
    for (unsigned y=0;y<16;y++) for (unsigned x=0;x<16;x++) {
        unsigned k=(y*16+x)*4;
        unsigned check=((x/4)^(y/4))&1;
        pixels[0][k]=check?220:90; pixels[0][k+1]=check?170:65; pixels[0][k+2]=75; pixels[0][k+3]=255;
        pixels[1][k]=128; pixels[1][k+1]=check?140:116; pixels[1][k+2]=252; pixels[1][k+3]=255;
        pixels[2][k]=255; pixels[2][k+1]=check?180:90; pixels[2][k+2]=255; pixels[2][k+3]=255;
    }
    if (r==ISABELL_SUCCESS)
        r=isabellCreateTextureSrgba8(d.physical,d.device,16,16,pixels[0],sizeof(pixels[0]),&d.maps[0]);
    for (int i=1;i<3 && r==ISABELL_SUCCESS;i++)
        r=isabellCreateTextureRGBA8(d.physical,d.device,16,16,pixels[i],sizeof(pixels[i]),&d.maps[i]);
    if (r==ISABELL_SUCCESS) r=isabellCreateSamplerResource(d.device,ISABELL_FILTER_LINEAR,&d.sampler);
    for (int i=0;i<3 && r==ISABELL_SUCCESS;i++) {
        IsabellPbrParams params={{0.6f,0.24f,0.07f,1},{i==1?1.0f:0.0f,0.15f+i*0.35f,0.12f,0},
            {0.5f,0.8f,1,4},{0,0,6,0}};
        IsabellPbrMaps maps={d.maps[0].view,d.maps[1].view,d.maps[2].view,d.sampler};
        r=isabellCreateMappedPbr(d.physical,d.device,&params,&maps,&d.materials[i]);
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
        for (int i=0;i<3;i++) isabellDestroyMappedPbr(d.device,&d.materials[i]);
        for (int i=0;i<3;i++) isabellDestroyImageResource(d.device,&d.maps[i]);
        isabellDestroySamplerResource(d.device,d.sampler);
        isabellDestroyBufferResource(d.device,&d.vertices); isabellDestroyBufferResource(d.device,&d.indices);
        isabellReleaseShader(d.device,d.vertex); isabellReleaseShader(d.device,d.fragment);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"PBR failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
