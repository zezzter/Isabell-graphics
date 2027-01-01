#include "isabell_window.h"
#include "isabell_render.h"
#include "isabell_resources.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct Vertex { float position[3], normal[3]; } Vertex;
static const Vertex vertices[] = {
    {{-1,-1,1},{0,0,1}},
    {{1,-1,1},{0,0,1}},
    {{1,1,1},{0,0,1}},
    {{-1,1,1},{0,0,1}},
    {{1,-1,-1},{0,0,-1}},
    {{-1,-1,-1},{0,0,-1}},
    {{-1,1,-1},{0,0,-1}},
    {{1,1,-1},{0,0,-1}},
    {{1,-1,1},{1,0,0}},
    {{1,-1,-1},{1,0,0}},
    {{1,1,-1},{1,0,0}},
    {{1,1,1},{1,0,0}},
    {{-1,-1,-1},{-1,0,0}},
    {{-1,-1,1},{-1,0,0}},
    {{-1,1,1},{-1,0,0}},
    {{-1,1,-1},{-1,0,0}},
    {{-1,1,1},{0,1,0}},
    {{1,1,1},{0,1,0}},
    {{1,1,-1},{0,1,0}},
    {{-1,1,-1},{0,1,0}},
    {{-1,-1,-1},{0,-1,0}},
    {{1,-1,-1},{0,-1,0}},
    {{1,-1,1},{0,-1,0}},
    {{-1,-1,1},{0,-1,0}},
};
static const uint16_t indices[] = {
    0,1,2,2,3,0,
    4,5,6,6,7,4,
    8,9,10,10,11,8,
    12,13,14,14,15,12,
    16,17,18,18,19,16,
    20,21,22,22,23,20,
};

typedef struct ShadowFrame {
    IsabellRenderTarget map;
    IsabellImageResource depth;
    IsabellFramebuffer screen;
    IsabellDescriptorResource descriptor;
} ShadowFrame;
typedef struct ShadowDemo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule shaders[4];
    IsabellGraphicsPipeline shadow,lit;
    IsabellBufferResource vertices,indices;
    IsabellSampler sampler;
    ShadowFrame* frames;
    uint32_t count;
    float angle;
} ShadowDemo;
static void release_frames(void* data) {
    ShadowDemo* d=data;
    for (uint32_t i=0;i<d->count;i++) {
        ShadowFrame* f=&d->frames[i];
        isabellDestroyDescriptorResource(d->device,&f->descriptor);
        isabellDestroyColorFramebuffer(d->device,f->screen);
        isabellDestroyImageResource(d->device,&f->depth);
        isabellDestroyRenderTarget(d->device,&f->map);
    }
    free(d->frames); d->frames=NULL; d->count=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->lit);
    isabellDestroyGraphicsPipelineResource(d->device,&d->shadow);
}
static IsabellResult record_shadow(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    ShadowDemo* d=data; IsabellWindowImages images;
    IsabellResult r=isabellGetWindowImages(d->window,&images);
    if (r!=ISABELL_SUCCESS || index>=images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!d->frames) {
        IsabellVertexInputBindingDescription binding={0,sizeof(Vertex),ISABELL_VERTEX_INPUT_RATE_VERTEX};
        IsabellVertexInputAttributeDescription attrs[2]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)},
            {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)}};
        IsabellPushConstantRange lightRange={ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc sh={0};
        sh.vertexShader=d->shaders[0]; sh.fragmentShader=d->shaders[1];
        sh.colorFormat=ISABELL_FORMAT_R32_SFLOAT; sh.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        sh.finalLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        sh.bindingCount=1; sh.bindings=&binding; sh.attributeCount=1; sh.attributes=attrs;
        sh.pushConstantCount=1; sh.pushConstants=&lightRange;
        r=isabellCreateGraphicsPipelineResource(d->device,&sh,&d->shadow);
        if (r!=ISABELL_SUCCESS) return r;
        IsabellDescriptorSetLayoutBinding db={0,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
        d->frames=calloc(images.count,sizeof(*d->frames));
        if (!d->frames) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        d->count=images.count;
        for (uint32_t i=0;i<d->count;i++) {
            ShadowFrame* f=&d->frames[i];
            r=isabellCreateShadowTarget(d->physical,d->device,&d->shadow,512,&f->map);
            if (r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d->device,&db,1,&f->descriptor);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
            isabellWriteTextureDescriptor(d->device,f->descriptor.set,0,f->map.color.view,d->sampler);
        }
        IsabellPushConstantRange range={ISABELL_SHADER_STAGE_VERTEX_BIT,0,2*sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc lit={0};
        lit.vertexShader=d->shaders[2]; lit.fragmentShader=d->shaders[3];
        lit.colorFormat=images.format; lit.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        lit.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        lit.bindingCount=1; lit.bindings=&binding; lit.attributeCount=2; lit.attributes=attrs;
        lit.setLayoutCount=1; lit.setLayouts=&d->frames[0].descriptor.layout;
        lit.pushConstantCount=1; lit.pushConstants=&range;
        r=isabellCreateGraphicsPipelineResource(d->device,&lit,&d->lit);
        for (uint32_t i=0;r==ISABELL_SUCCESS && i<d->count;i++) {
            ShadowFrame* f=&d->frames[i];
            r=isabellCreateDepthImage(d->physical,d->device,images.extent.width,images.extent.height,ISABELL_FORMAT_D32_SFLOAT,&f->depth);
            if (r==ISABELL_SUCCESS) r=isabellCreateDepthFramebuffer(d->device,&d->lit,images.views[i],f->depth.view,
                images.extent.width,images.extent.height,&f->screen);
        }
        if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
    }
    ShadowFrame* f=&d->frames[index];
    IsabellMat4 model=isabellMatRotationY(d->angle);
    IsabellMat4 lightView=isabellMatLookAt((IsabellVec3){3,4,5},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 lightProj=isabellMatPerspective(1.1f,1,0.1f,30);
    IsabellMat4 light=isabellMatMultiply(lightProj,isabellMatMultiply(lightView,model));
    isabellCmdBeginShadowPass(cmd,&d->shadow,&f->map);
    isabellCmdBindMesh(cmd,d->vertices.buffer,0,d->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    isabellCmdPushConstants(cmd,d->shadow.layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(light),&light);
    isabellCmdDrawIndexedMesh(cmd,36); isabellCmdEndColorPass(cmd);
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,0,4.5f},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)images.extent.width/images.extent.height,0.1f,100);
    IsabellMat4 matrices[2]={isabellMatMultiply(proj,isabellMatMultiply(view,model)),light};
    const float clear[4]={0.03f,0.04f,0.07f,1};
    isabellCmdBeginColorPass(cmd,&d->lit,f->screen,images.extent.width,images.extent.height,clear);
    isabellCmdPushConstants(cmd,d->lit.layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(matrices),matrices);
    isabellCmdBindGraphicsDescriptors(cmd,&d->lit,0,1,&f->descriptor.set);
    isabellCmdBindMesh(cmd,d->vertices.buffer,0,d->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    isabellCmdDrawIndexedMesh(cmd,36); isabellCmdEndColorPass(cmd);
    d->angle+=0.012f; return ISABELL_SUCCESS;
}
static IsabellResult load_shader(const IsabellGraphicsDevice* device, const char* path, IsabellShaderModule* out) {
    FILE* f = fopen(path, "rb");
    if (!f) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (fseek(f, 0, SEEK_END) || ftell(f) < 0) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    long length = ftell(f);
    if (fseek(f, 0, SEEK_SET) || length < 20 || length % 4) { fclose(f); return ISABELL_ERROR_INITIALIZATION_FAILED; }
    uint32_t* words = malloc((size_t)length);
    if (!words) { fclose(f); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
    size_t read = fread(words, 1, (size_t)length, f);
    fclose(f);
    IsabellResult r = read == (size_t)length ? isabellLoadShaderSpirv(device, words, read, out) : ISABELL_ERROR_INITIALIZATION_FAILED;
    free(words);
    return r;
}


int main(int argc,char** argv) {
    if (argc<5) { fprintf(stderr,"Usage: %s shadow.vert.spv shadow.frag.spv shadow_lit.vert.spv shadow_lit.frag.spv [frames]\n",argv[0]); return 1; }
    ShadowDemo d={0};
    IsabellResult r=isabellCreateWindow("Isabell shadow map",800,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) { d.device=images.device; d.physical=images.physical; }
    for (int i=0;i<4 && r==ISABELL_SUCCESS;i++) r=load_shader(d.device,argv[i+1],&d.shaders[i]);
    if (r==ISABELL_SUCCESS) r=isabellCreateSamplerResource(d.device,ISABELL_FILTER_NEAREST,&d.sampler);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(vertices),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&d.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(indices),ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&d.indices);
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>5?(unsigned)strtoul(argv[5],NULL,10):0, frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record_shadow,&d);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        isabellDestroyBufferResource(d.device,&d.vertices); isabellDestroyBufferResource(d.device,&d.indices);
        isabellDestroySamplerResource(d.device,d.sampler);
        for (int i=0;i<4;i++) isabellReleaseShader(d.device,d.shaders[i]);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Shadow demo failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
