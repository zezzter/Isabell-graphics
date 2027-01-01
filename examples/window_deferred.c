#include "isabell_window.h"
#include "isabell_render.h"
#include "isabell_resources.h"
#include "isabell_util.h"
#include <math.h>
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


typedef struct Frame {
    IsabellImageResource images[2],depth;
    IsabellFramebuffer geometry,screen;
    IsabellDescriptorResource descriptors;
} Frame;
typedef struct Demo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule shaders[4];
    IsabellBufferResource vertices,indices;
    IsabellGraphicsPipeline geometry,lighting;
    IsabellSampler sampler;
    Frame* frames;
    uint32_t count,gbufferWidth,gbufferHeight;
    float angle;
} Demo;
static void release_frames(void* data) {
    Demo* d=data;
    for(uint32_t i=0;i<d->count;i++) {
        Frame* f=&d->frames[i];
        isabellDestroyColorFramebuffer(d->device,f->geometry);
        isabellDestroyColorFramebuffer(d->device,f->screen);
        isabellDestroyDescriptorResource(d->device,&f->descriptors);
        for(int j=0;j<2;j++) isabellDestroyImageResource(d->device,&f->images[j]);
        isabellDestroyImageResource(d->device,&f->depth);
    }
    free(d->frames); d->frames=NULL; d->count=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->lighting);
    isabellDestroyGraphicsPipelineResource(d->device,&d->geometry);
}
static int supports_color(IsabellPhysicalDevice p,IsabellFormat fmt) {
    IsabellFormatProperties props;
    isabellGetPhysicalDeviceFormatProperties(p,fmt,&props);
    IsabellFormatFeatureFlags need=ISABELL_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT|ISABELL_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
    return (props.optimalTilingFeatures&need)==need;
}
static float setting(const char* name,float fallback,float lo,float hi) {
    const char* text=getenv(name);
    if (!text || !*text) return fallback;
    char* end=NULL; float v=strtof(text,&end);
    return end!=text && !*end && isfinite(v) && v>=lo && v<=hi?v:fallback;
}
static IsabellResult record(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    Demo* d=data; IsabellWindowImages w;
    IsabellResult r=isabellGetWindowImages(d->window,&w);
    if(r!=ISABELL_SUCCESS || index>=w.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t width=w.extent.width,height=w.extent.height;
    if(!d->frames) {
        /* Alpha stores roughness, so albedo requires four channels. */
        IsabellFormat albedo=ISABELL_FORMAT_R8G8B8A8_UNORM;
        IsabellFormat normal=supports_color(d->physical,ISABELL_FORMAT_R8G8_UNORM)?
            ISABELL_FORMAT_R8G8_UNORM:ISABELL_FORMAT_R8G8B8A8_UNORM;
        IsabellFormatProperties depthProps;
        isabellGetPhysicalDeviceFormatProperties(d->physical,ISABELL_FORMAT_D16_UNORM,&depthProps);
        IsabellFormatFeatureFlags depthNeed=ISABELL_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT|ISABELL_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
        IsabellFormat depth=(depthProps.optimalTilingFeatures&depthNeed)==depthNeed?
            ISABELL_FORMAT_D16_UNORM:ISABELL_FORMAT_D32_SFLOAT;
        unsigned bpp=(albedo==ISABELL_FORMAT_R8G8B8_UNORM?3u:4u)+
            (normal==ISABELL_FORMAT_R8G8_UNORM?2u:4u)+(depth==ISABELL_FORMAT_D16_UNORM?2u:4u);
        float scale=setting("ISABELL_GBUFFER_SCALE",0.75f,0.1f,1.0f);
        float budget=setting("ISABELL_GBUFFER_BUDGET_MIB",32.0f,1.0f,65536.0f)*1048576.0f*0.8f;
        double full=(double)width*height*w.count*bpp;
        if (full*scale*scale>budget) scale=(float)sqrt(budget/full);
        IsabellExtent2D extent=isabellRenderExtent((IsabellExtent2D){width,height},scale,8);
        if (!extent.width || !extent.height) return ISABELL_ERROR_INITIALIZATION_FAILED;
        d->gbufferWidth=extent.width; d->gbufferHeight=extent.height;
        fprintf(stderr,"G-buffer %ux%u, formats %d/%d/%d, estimated %u bytes/pixel\n",
            extent.width,extent.height,(int)albedo,(int)normal,(int)depth,bpp);
        IsabellVertexInputBindingDescription binding={0,sizeof(Vertex),ISABELL_VERTEX_INPUT_RATE_VERTEX};
        IsabellVertexInputAttributeDescription attrs[]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)},
            {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)}};
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,128};
        IsabellFormat extra[]={normal};
        IsabellFormat formats[]={albedo,normal};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->shaders[0]; desc.fragmentShader=d->shaders[1];
        desc.colorFormat=albedo; desc.extraColorCount=1; desc.extraColorFormats=extra;
        desc.depthFormat=depth; desc.sampledDepth=1;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=2; desc.attributes=attrs;
        desc.pushConstantCount=1; desc.pushConstants=&pc;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->geometry);
        if(r!=ISABELL_SUCCESS) return r;
        d->frames=calloc(w.count,sizeof(Frame));
        if(!d->frames) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        d->count=w.count;
        IsabellDescriptorSetLayoutBinding bindings[3];
        for(int j=0;j<3;j++) bindings[j]=(IsabellDescriptorSetLayoutBinding){j,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
        for(uint32_t i=0;i<w.count;i++) {
            Frame* f=&d->frames[i]; IsabellImageView views[4]={0};
            for(int j=0;j<2 && r==ISABELL_SUCCESS;j++) {
                r=isabellCreateRenderImage(d->physical,d->device,d->gbufferWidth,d->gbufferHeight,formats[j],&f->images[j]);
                views[j]=f->images[j].view;
            }
            if(r==ISABELL_SUCCESS) r=isabellCreateSampledDepthImage(d->physical,d->device,d->gbufferWidth,d->gbufferHeight,depth,&f->depth);
            views[2]=f->depth.view;
            if(r==ISABELL_SUCCESS) r=isabellCreateMultiColorFramebuffer(d->device,&d->geometry,views,3,d->gbufferWidth,d->gbufferHeight,&f->geometry);
            if(r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d->device,bindings,3,&f->descriptors);
            if(r!=ISABELL_SUCCESS) { release_frames(d); return r; }
            for(int j=0;j<3;j++) isabellWriteTextureDescriptor(d->device,f->descriptors.set,j,views[j],d->sampler);
        }
        IsabellGraphicsPipelineDesc light={0};
        IsabellPushConstantRange cam={ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,128};
        light.vertexShader=d->shaders[2]; light.fragmentShader=d->shaders[3];
        light.colorFormat=w.format; light.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        light.setLayoutCount=1; light.setLayouts=&d->frames[0].descriptors.layout;
        light.pushConstantCount=1; light.pushConstants=&cam;
        r=isabellCreateGraphicsPipelineResource(d->device,&light,&d->lighting);
        for(uint32_t i=0;i<w.count && r==ISABELL_SUCCESS;i++)
            r=isabellCreateColorFramebuffer(d->device,&d->lighting,w.views[i],width,height,&d->frames[i].screen);
        if(r!=ISABELL_SUCCESS) { release_frames(d); return r; }
    }
    Frame* f=&d->frames[index];
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,2.3f,6},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)width/height,0.1f,100);
    IsabellMat4 vp=isabellMatMultiply(proj,view);
    IsabellMat4 camera[2]={vp};
    if (!isabellMatInverse(&vp,&camera[1])) return ISABELL_ERROR_INITIALIZATION_FAILED;
    const float clear[4]={0,0,0,0},black[4]={0,0,0,1};
    isabellCmdBeginColorPass(cmd,&d->geometry,f->geometry,d->gbufferWidth,d->gbufferHeight,clear);
    isabellCmdBindMesh(cmd,d->vertices.buffer,0,d->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    for(int i=0;i<3;i++) {
        IsabellMat4 model=isabellMatIdentity();
        if(i==0) { model.m[0]=5; model.m[5]=0.08f; model.m[10]=5; model.m[13]=-1; }
        else {
            IsabellMat4 t=isabellMatIdentity(); t.m[12]=(i==1?-1.2f:1.2f);
            model=isabellMatMultiply(t,isabellMatRotationY(d->angle*(i==1?1:-1)));
        }
        IsabellMat4 mvp=isabellMatMultiply(vp,model);
        isabellCmdSceneConstants(cmd,&d->geometry,&mvp,&model);
        isabellCmdDrawIndexedMesh(cmd,36);
    }
    isabellCmdEndColorPass(cmd);
    isabellCmdBeginColorPass(cmd,&d->lighting,f->screen,width,height,black);
    isabellCmdBindGraphicsDescriptors(cmd,&d->lighting,0,1,&f->descriptors.set);
    isabellCmdPushConstants(cmd,d->lighting.layout,ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(camera),camera);
    isabellCmdDrawVertices(cmd,&d->lighting,3,1);
    isabellCmdEndColorPass(cmd); d->angle+=0.01f;
    return ISABELL_SUCCESS;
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
    if(argc<5) { fprintf(stderr,"Usage: %s pbr.vert.spv gbuffer.frag.spv post.vert.spv deferred.frag.spv [frames]\n",argv[0]); return 1; }
    Demo d={0};
    IsabellResult r=isabellCreateWindow("Isabell deferred",900,600,&d.window);
    if(r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages w;
    r=isabellGetWindowImages(d.window,&w);
    if(r==ISABELL_SUCCESS) { d.device=w.device; d.physical=w.physical; }
    for(int i=0;i<4 && r==ISABELL_SUCCESS;i++) r=load_shader(d.device,argv[i+1],&d.shaders[i]);
    if(r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(vertices),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&d.vertices);
    if(r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(indices),ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&d.indices);
    if(r==ISABELL_SUCCESS) r=isabellCreateSamplerResource(d.device,ISABELL_FILTER_NEAREST,&d.sampler);
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>5?(unsigned)strtoul(argv[5],NULL,10):0,frames=0;
    while(r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record,&d);
        if(r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if(limit && ++frames>=limit) break;
    }
    if(d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        for(int i=0;i<4;i++) isabellReleaseShader(d.device,d.shaders[i]);
        isabellDestroySamplerResource(d.device,d.sampler);
        isabellDestroyBufferResource(d.device,&d.vertices);
        isabellDestroyBufferResource(d.device,&d.indices);
    }
    isabellDestroyWindow(d.window);
    if(r!=ISABELL_SUCCESS) fprintf(stderr,"Deferred demo failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
