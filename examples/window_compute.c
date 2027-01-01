#include "isabell_window.h"
#include "isabell_scene.h"
#include "isabell_visibility.h"
#include "isabell_pool.h"
#include "isabell_images.h"
#include "isabell_compute.h"
#include "isabell_descriptors.h"
#include "isabell_resources.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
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

typedef struct Cube {
    IsabellWindow* window;
    const IsabellGraphicsDevice* device;
    IsabellPhysicalDevice physical;
    IsabellShaderModule vertex,fragment,computeShader;
    IsabellBufferResource vertices,indices;
    IsabellBufferPool* pool;
    IsabellBufferSlice slice;
    IsabellDescriptorResource descriptor;
    IsabellComputePipeline compute;
    IsabellPipelineCache cache;
    IsabellGraphicsPipeline pipeline;
    IsabellFramebuffer* frames;
    IsabellImageResource* depths;
    uint32_t count;
    float angle;
} Cube;
static void release_frames(void* data) {
    Cube* c = data;
    for (uint32_t i=0;i<c->count;i++) {
        if (c->frames) isabellDestroyColorFramebuffer(c->device,c->frames[i]);
        if (c->depths) isabellDestroyImageResource(c->device,&c->depths[i]);
    }
    free(c->frames); free(c->depths); c->frames=NULL; c->depths=NULL; c->count=0;
    isabellDestroyGraphicsPipelineResource(c->device,&c->pipeline);
}

static IsabellResult record_cube(IsabellCommandBuffer cmd, uint32_t index, void* data) {
    Cube* c=data;
    IsabellWindowImages images;
    IsabellResult r=isabellGetWindowImages(c->window,&images);
    if (r!=ISABELL_SUCCESS || index>=images.count) return ISABELL_ERROR_INITIALIZATION_FAILED;
    if (!c->frames) {
        IsabellVertexInputBindingDescription binding={0, sizeof(Vertex), ISABELL_VERTEX_INPUT_RATE_VERTEX};
        IsabellVertexInputAttributeDescription attrs[2]={
            {0,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,position)},
            {1,0,ISABELL_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,normal)}};
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,2*sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=c->vertex; desc.fragmentShader=c->fragment;
        desc.colorFormat=images.format; desc.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=2; desc.attributes=attrs;
        desc.pushConstantCount=1; desc.pushConstants=&pc; desc.cache=c->cache;
        r=isabellCreateGraphicsPipelineResource(c->device,&desc,&c->pipeline);
        if (r!=ISABELL_SUCCESS) return r;
        c->count=images.count;
        c->frames=calloc(c->count,sizeof(*c->frames)); c->depths=calloc(c->count,sizeof(*c->depths));
        if (!c->frames || !c->depths) { release_frames(c); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        for (uint32_t i=0;i<c->count;i++) {
            r=isabellCreateDepthImage(c->physical,c->device,images.extent.width,images.extent.height,
                ISABELL_FORMAT_D32_SFLOAT,&c->depths[i]);
            if (r==ISABELL_SUCCESS) r=isabellCreateDepthFramebuffer(c->device,&c->pipeline,images.views[i],
                c->depths[i].view,images.extent.width,images.extent.height,&c->frames[i]);
            if (r!=ISABELL_SUCCESS) { release_frames(c); return r; }
        }
    }
    IsabellMat4 model=isabellMatMultiply(isabellMatRotationY(c->angle),isabellMatRotationX(0.45f));
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,0,4.5f},(IsabellVec3){0,0,0},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)images.extent.width/images.extent.height,0.1f,100.0f);
    IsabellMat4 mvp=isabellMatMultiply(proj,isabellMatMultiply(view,model));
    IsabellBuffer buffer=isabellGetPoolBuffer(c->pool);
    IsabellBufferMemoryBarrier before={0};
    before.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    before.srcAccessMask=ISABELL_ACCESS_INDIRECT_COMMAND_READ_BIT;
    before.dstAccessMask=ISABELL_ACCESS_SHADER_WRITE_BIT;
    before.srcQueueFamilyIndex=before.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
    before.buffer=buffer; before.offset=c->slice.offset; before.size=c->slice.size;
    isabellCmdPipelineBarrier(cmd,ISABELL_PIPELINE_STAGE_DRAW_INDIRECT_BIT,
        ISABELL_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,NULL,1,&before,0,NULL);
    isabellCmdBindDescriptorSets(cmd,ISABELL_PIPELINE_BIND_POINT_COMPUTE,c->compute.layout,0,1,&c->descriptor.set,0,NULL);
    isabellCmdDispatchCompute(cmd,&c->compute,1,1,1);
    isabellCmdComputeToIndirect(cmd,buffer,c->slice.offset,c->slice.size);
    const float clear[4]={0.025f,0.035f,0.06f,1};
    isabellCmdBeginColorPass(cmd,&c->pipeline,c->frames[index],images.extent.width,images.extent.height,clear);
    isabellCmdBindMesh(cmd,c->vertices.buffer,0,c->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    isabellCmdSceneConstants(cmd,&c->pipeline,&mvp,&model);
    isabellCmdDrawIndexedIndirectOne(cmd,buffer,c->slice.offset);
    isabellCmdEndColorPass(cmd);
    c->angle += 0.012f;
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
    if (argc<4) { fprintf(stderr,"Usage: %s cube.vert.spv cube.frag.spv indirect.comp.spv [frames]\n",argv[0]); return 1; }
    Cube c={0};
    IsabellResult r=isabellCreateWindow("Isabell compute indirect",800,600,&c.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(c.window,&images);
    if (r==ISABELL_SUCCESS) { c.device=images.device; c.physical=images.physical; }
    if (r==ISABELL_SUCCESS) r=load_shader(c.device,argv[1],&c.vertex);
    if (r==ISABELL_SUCCESS) r=load_shader(c.device,argv[2],&c.fragment);
    if (r==ISABELL_SUCCESS) r=load_shader(c.device,argv[3],&c.computeShader);
    if (r==ISABELL_SUCCESS) r=isabellCreatePipelineCacheResource(c.physical,c.device,NULL,0,&c.cache);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(c.physical,c.device,sizeof(vertices),
        ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&c.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(c.physical,c.device,sizeof(indices),
        ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&c.indices);
    if (r==ISABELL_SUCCESS) r=isabellCreateDeviceBufferPool(c.physical,c.device,4096,
        ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT|ISABELL_BUFFER_USAGE_INDIRECT_BUFFER_BIT,&c.pool);
    if (r==ISABELL_SUCCESS) r=isabellAllocatePoolSlice(c.pool,sizeof(IsabellDrawIndexedIndirectCommand),4,&c.slice);
    if (r==ISABELL_SUCCESS) {
        IsabellDrawIndexedIndirectCommand initial={36,1,0,0,0};
        r=isabellUploadDevicePoolSlice(c.pool,&c.slice,&initial,sizeof(initial));
    }
    IsabellDescriptorSetLayoutBinding binding={0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL};
    if (r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(c.device,&binding,1,&c.descriptor);
    if (r==ISABELL_SUCCESS) {
        isabellWriteBufferDescriptor(c.device,c.descriptor.set,0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            isabellGetPoolBuffer(c.pool),c.slice.offset,c.slice.size);
        IsabellComputeDesc desc={0};
        desc.shader=c.computeShader; desc.setLayoutCount=1; desc.setLayouts=&c.descriptor.layout; desc.cache=c.cache;
        r=isabellCreateComputePipelineResource(c.physical,c.device,&desc,&c.compute);
    }
    isabellSetWindowImagesRelease(c.window,release_frames,&c);
    unsigned limit=argc>4?(unsigned)strtoul(argv[4],NULL,10):0,frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(c.window)) {
        r=isabellPresentRecorded(c.window,record_cube,&c);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (c.device) {
        isabellDeviceWaitIdle(c.device->handle);
        if (c.cache && r==ISABELL_SUCCESS) {
            size_t size=0;
            r=isabellExportPipelineCache(c.device,c.cache,&size,NULL);
            void* bytes=(r==ISABELL_SUCCESS && size)?malloc(size):NULL;
            if (r==ISABELL_SUCCESS && !bytes) r=ISABELL_ERROR_OUT_OF_HOST_MEMORY;
            if (r==ISABELL_SUCCESS) r=isabellExportPipelineCache(c.device,c.cache,&size,bytes);
            if (r==ISABELL_SUCCESS) {
                IsabellPipelineCache restored=ISABELL_NULL_HANDLE;
                r=isabellCreatePipelineCacheResource(c.physical,c.device,bytes,size,&restored);
                isabellDestroyPipelineCacheResource(c.device,restored);
            }
            free(bytes);
        }
        isabellDestroyComputePipelineResource(c.device,&c.compute);
        isabellDestroyDescriptorResource(c.device,&c.descriptor);
        isabellDestroyBufferPool(c.pool);
        isabellDestroyBufferResource(c.device,&c.vertices); isabellDestroyBufferResource(c.device,&c.indices);
        isabellReleaseShader(c.device,c.vertex); isabellReleaseShader(c.device,c.fragment);
        isabellReleaseShader(c.device,c.computeShader);
        isabellDestroyPipelineCacheResource(c.device,c.cache);
    }
    isabellDestroyWindow(c.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Compute demo failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
