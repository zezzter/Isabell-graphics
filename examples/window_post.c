#include "isabell_window.h"
#include "isabell_render.h"
#include "isabell_msaa.h"
#include "isabell_graph.h"
#include "isabell_image_graph.h"
#include "isabell_resources.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct PostFrame {
    IsabellMsaaTarget target;
    IsabellFramebuffer screen;
    IsabellDescriptorResource descriptors;
    IsabellGpuTimer timer;
    int timerUsed;
} PostFrame;
typedef struct PostDemo {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule shaders[4];
    IsabellGraphicsPipeline scene, post;
    IsabellSampler sampler;
    PostFrame* frames;
    uint32_t count, index, width, height;
    IsabellImageGraph graph;
    IsabellImagePass passes[2];
    IsabellGraphImageUse uses[2];
} PostDemo;

static void release_frames(void* data) {
    PostDemo* d=data;
    for (uint32_t i=0;i<d->count;i++) {
        PostFrame* f=&d->frames[i];
        isabellDestroyGpuTimer(d->device,&f->timer);
        isabellDestroyDescriptorResource(d->device,&f->descriptors);
        isabellDestroyColorFramebuffer(d->device,f->screen);
        isabellDestroyMsaaTarget(d->device,&f->target);
    }
    free(d->frames); d->frames=NULL; d->count=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->post);
    isabellDestroyGraphicsPipelineResource(d->device,&d->scene);
}
static IsabellResult scene_pass(IsabellCommandBuffer cmd,void* data) {
    PostDemo* d=data;
    const float clear[4]={0.03f,0.04f,0.08f,1};
    isabellCmdBeginColorPass(cmd,&d->scene,d->frames[d->index].target.framebuffer,d->width,d->height,clear);
    isabellCmdDrawVertices(cmd,&d->scene,3,1);
    isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
}
static IsabellResult post_pass(IsabellCommandBuffer cmd,void* data) {
    PostDemo* d=data; PostFrame* f=&d->frames[d->index];
    const float clear[4]={0,0,0,1};
    isabellCmdBeginColorPass(cmd,&d->post,f->screen,d->width,d->height,clear);
    IsabellMaterial material={f->descriptors.set,{1,1,1,1}};
    isabellCmdBindMaterial(cmd,&d->post,&material,0,0);
    isabellCmdDrawVertices(cmd,&d->post,3,1);
    isabellCmdEndColorPass(cmd);
    return ISABELL_SUCCESS;
}
static IsabellResult record_post(IsabellCommandBuffer cmd,uint32_t index,void* data) {
    PostDemo* d=data; IsabellWindowImages images;
    IsabellResult r=isabellGetWindowImages(d->window,&images);
    if (r!=ISABELL_SUCCESS || index>=images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!d->frames) {
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->shaders[0]; desc.fragmentShader=d->shaders[1];
        desc.colorFormat=ISABELL_FORMAT_R16G16B16A16_SFLOAT;
        desc.samples=ISABELL_SAMPLE_COUNT_4_BIT;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->scene);
        if (r!=ISABELL_SUCCESS) return r;
        IsabellDescriptorSetLayoutBinding binding={0,ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,ISABELL_SHADER_STAGE_FRAGMENT_BIT,NULL};
        d->frames=calloc(images.count,sizeof(*d->frames));
        if (!d->frames) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        d->count=images.count;
        for (uint32_t i=0;i<d->count;i++) {
            PostFrame* f=&d->frames[i];
            r=isabellCreateMsaaTarget(d->physical,d->device,&d->scene,images.extent.width,images.extent.height,
                ISABELL_FORMAT_R16G16B16A16_SFLOAT,ISABELL_FORMAT_UNDEFINED,&f->target);
            if (r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d->device,&binding,1,&f->descriptors);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
            isabellWriteTextureDescriptor(d->device,f->descriptors.set,0,f->target.resolve.view,d->sampler);
            /* Timestamp support is optional. */
            isabellCreateGpuTimer(d->physical,d->device,&f->timer);
        }
        IsabellGraphicsPipelineDesc post={0};
        post.vertexShader=d->shaders[2]; post.fragmentShader=d->shaders[3];
        post.colorFormat=images.format; post.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        post.setLayoutCount=1; post.setLayouts=&d->frames[0].descriptors.layout;
        IsabellPushConstantRange tint={ISABELL_SHADER_STAGE_FRAGMENT_BIT,0,4*sizeof(float)};
        post.pushConstantCount=1; post.pushConstants=&tint;
        /* All independently created layouts have identical bindings. */
        r=isabellCreateGraphicsPipelineResource(d->device,&post,&d->post);
        if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        for (uint32_t i=0;i<d->count;i++) {
            r=isabellCreateColorFramebuffer(d->device,&d->post,images.views[i],images.extent.width,images.extent.height,&d->frames[i].screen);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        }
    }
    d->index=index; d->width=images.extent.width; d->height=images.extent.height;
    PostFrame* f=&d->frames[index];
    if (f->timer.pool) {
        double ms=0;
        if (f->timerUsed && isabellReadGpuTimer(d->device,&f->timer,&ms)==ISABELL_SUCCESS) {
            static unsigned samples=0;
            if (++samples%120==0) printf("GPU passes: %.3f ms\n",ms);
        }
        isabellCmdBeginGpuTimer(cmd,&f->timer); f->timerUsed=1;
    }
    IsabellGraphImage image={0};
    image.image=f->target.resolve.image;
    image.range.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
    image.range.levelCount=image.range.layerCount=1;
    image.initialState=ISABELL_GRAPH_UNDEFINED;
    r=isabellRecordImageGraph(cmd,&d->graph,d->passes,&image);
    if (f->timer.pool) isabellCmdEndGpuTimer(cmd,&f->timer);
    return r;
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
    if (argc<5) { fprintf(stderr,"Usage: %s triangle.vert.spv triangle.frag.spv post.vert.spv post.frag.spv [frames]\n",argv[0]); return 1; }
    PostDemo d={0};
    IsabellResult r=isabellCreateWindow("Isabell offscreen post",800,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) { d.device=images.device; d.physical=images.physical; }
    for (int i=0;i<4 && r==ISABELL_SUCCESS;i++) r=load_shader(d.device,argv[i+1],&d.shaders[i]);
    if (r==ISABELL_SUCCESS) r=isabellCreateSamplerResource(d.device,ISABELL_FILTER_LINEAR,&d.sampler);
    d.uses[0]=(IsabellGraphImageUse){0,ISABELL_GRAPH_COLOR,ISABELL_GRAPH_SAMPLED};
    d.uses[1]=(IsabellGraphImageUse){0,ISABELL_GRAPH_SAMPLED,ISABELL_GRAPH_SAMPLED};
    d.passes[0]=(IsabellImagePass){{0,scene_pass,&d},1,&d.uses[0]};
    d.passes[1]=(IsabellImagePass){{1,post_pass,&d},1,&d.uses[1]};
    if (r==ISABELL_SUCCESS) r=isabellCompileImageGraph(d.passes,2,1,&d.graph);
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>5?(unsigned)strtoul(argv[5],NULL,10):0, frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record_post,&d);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        for (int i=0;i<4;i++) isabellReleaseShader(d.device,d.shaders[i]);
        isabellDestroySamplerResource(d.device,d.sampler);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Post demo failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
