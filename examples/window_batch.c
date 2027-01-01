#include "isabell_window.h"
#include "isabell_batch.h"
#include "isabell_descriptors.h"
#include "isabell_images.h"
#include "isabell_resources.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct BatchDemo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule vertex, fragment;
    IsabellImageResource texture;
    IsabellSampler sampler;
    IsabellDescriptorResource descriptors;
    IsabellGraphicsPipeline pipeline;
    IsabellFramebuffer* frames;
    IsabellQuadBatch** batches;
    uint32_t count,quads;
} BatchDemo;
static void release_frames(void* data) {
    BatchDemo* d=data;
    for (uint32_t i=0;i<d->count;i++) {
        if (d->frames) isabellDestroyColorFramebuffer(d->device,d->frames[i]);
        if (d->batches) isabellDestroyQuadBatch(d->device,d->batches[i]);
    }
    free(d->frames); free(d->batches); d->frames=NULL; d->batches=NULL; d->count=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->pipeline);
}
static IsabellResult record_batch(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    BatchDemo* d=data;
    IsabellWindowImages images;
    IsabellResult r=isabellGetWindowImages(d->window,&images);
    if (r!=ISABELL_SUCCESS || index>=images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!d->frames) {
        IsabellVertexInputBindingDescription binding={0,sizeof(IsabellBatchVertex),ISABELL_VERTEX_INPUT_RATE_VERTEX};
        IsabellVertexInputAttributeDescription attrs[3]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(IsabellBatchVertex,position)},
            {1,0,ISABELL_FORMAT_R32G32_SFLOAT,offsetof(IsabellBatchVertex,uv)},
            {2,0,ISABELL_FORMAT_R32G32B32A32_SFLOAT,offsetof(IsabellBatchVertex,color)}};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->vertex; desc.fragmentShader=d->fragment; desc.colorFormat=images.format;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.blendMode=ISABELL_BLEND_ALPHA; desc.disableDepthWrite=1;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=3; desc.attributes=attrs;
        desc.setLayoutCount=1; desc.setLayouts=&d->descriptors.layout;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->pipeline);
        if (r!=ISABELL_SUCCESS) return r;
        d->count=images.count;
        d->frames=calloc(d->count,sizeof(*d->frames)); d->batches=calloc(d->count,sizeof(*d->batches));
        if (!d->frames || !d->batches) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        for (uint32_t i=0;i<d->count;i++) {
            r=isabellCreateColorFramebuffer(d->device,&d->pipeline,images.views[i],images.extent.width,images.extent.height,&d->frames[i]);
            if (r==ISABELL_SUCCESS) r=isabellCreateQuadBatch(d->physical,d->device,d->quads,&d->batches[i]);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        }
    }
    IsabellQuadBatch* batch=d->batches[index];
    isabellBeginQuadBatch(batch);
    unsigned columns=d->quads>1000?128:40;
    unsigned rows=(d->quads+columns-1)/columns;
    for (unsigned i=0;i<d->quads;i++) {
        float x=-0.98f+(i%columns)*(1.96f/columns), y=-0.98f+(i/columns)*(1.96f/rows);
        float z=(float)(i%10)*0.08f, red=(float)(i%columns)/columns;
        IsabellBatchVertex v[4]={
            {{x,y,z},{0,0},{red,0.6f,1,0.65f}},
            {{x+2.6f/columns,y,z},{1,0},{red,0.6f,1,0.65f}},
            {{x+2.6f/columns,y+1.5f/rows,z},{1,1},{red,0.6f,1,0.65f}},
            {{x,y+1.5f/rows,z},{0,1},{red,0.6f,1,0.65f}}};
        if (!isabellAddQuad(batch,v)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    }
    const float clear[4]={0.02f,0.03f,0.05f,1};
    isabellCmdBeginColorPass(cmd,&d->pipeline,d->frames[index],images.extent.width,images.extent.height,clear);
    isabellCmdBindGraphicsDescriptors(cmd,&d->pipeline,0,1,&d->descriptors.set);
    isabellCmdDrawQuadBatch(cmd,batch);
    isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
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
    if (argc<3) { fprintf(stderr,"Usage: %s batch.vert.spv batch.frag.spv [frames] [quads]\n",argv[0]); return 1; }
    BatchDemo d={0};
    unsigned long requested=argc>4?strtoul(argv[4],NULL,10):1000;
    if (!requested || requested>1000000) { fprintf(stderr,"quads must be 1..1000000\n"); return 1; }
    d.quads=(uint32_t)requested;
    IsabellResult r=isabellCreateWindow("Isabell quad batch",800,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) {
        d.device=images.device; d.physical=images.physical;
        r=load_shader(d.device,argv[1],&d.vertex);
    }
    if (r==ISABELL_SUCCESS) r=load_shader(d.device,argv[2],&d.fragment);
    const unsigned char white[4]={255,255,255,255};
    if (r==ISABELL_SUCCESS) r=isabellCreateTextureRGBA8(d.physical,d.device,1,1,white,4,&d.texture);
    if (r==ISABELL_SUCCESS) r=isabellCreateSamplerResource(d.device,ISABELL_FILTER_LINEAR,&d.sampler);
    IsabellDescriptorSetLayoutBinding binding={0,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
    if (r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d.device,&binding,1,&d.descriptors);
    if (r==ISABELL_SUCCESS) isabellWriteTextureDescriptor(d.device,d.descriptors.set,0,d.texture.view,d.sampler);
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>3?(unsigned)strtoul(argv[3],NULL,10):0, frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record_batch,&d);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        isabellDestroyDescriptorResource(d.device,&d.descriptors);
        isabellDestroySamplerResource(d.device,d.sampler);
        isabellDestroyImageResource(d.device,&d.texture);
        isabellReleaseShader(d.device,d.vertex); isabellReleaseShader(d.device,d.fragment);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Batch failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
