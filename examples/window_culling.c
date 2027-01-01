#include "isabell_window.h"
#include "isabell_culling.h"
#include "isabell_descriptors.h"
#include "isabell_images.h"
#include "isabell_resources.h"
#include "isabell_pool.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

enum { OBJECTS=1200 };
typedef struct Sphere { float x,y,z,r; } Sphere;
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
    IsabellShaderModule shaders[3];
    IsabellBufferResource vertices,indices,spheres,visible,indirect;
    IsabellDescriptorResource descriptors;
    IsabellComputePipeline compute;
    IsabellGraphicsPipeline graphics;
    IsabellFramebuffer* frames;
    IsabellImageResource* depths;
    uint32_t frameCount;
    IsabellMat4 vp;
    IsabellFrustum frustum;
} Demo;
static void release_frames(void* data) {
    Demo* d=data;
    for (uint32_t i=0;i<d->frameCount;i++) {
        if (d->frames) isabellDestroyColorFramebuffer(d->device,d->frames[i]);
        if (d->depths) isabellDestroyImageResource(d->device,&d->depths[i]);
    }
    free(d->frames); free(d->depths); d->frames=NULL; d->depths=NULL; d->frameCount=0;
    isabellDestroyGraphicsPipelineResource(d->device,&d->graphics);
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
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(IsabellMat4)};
        IsabellGraphicsPipelineDesc desc={0};
        desc.vertexShader=d->shaders[1]; desc.fragmentShader=d->shaders[2];
        desc.colorFormat=images.format; desc.depthFormat=ISABELL_FORMAT_D32_SFLOAT;
        desc.finalLayout=ISABELL_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        desc.bindingCount=1; desc.bindings=&binding; desc.attributeCount=2; desc.attributes=attrs;
        desc.pushConstantCount=1; desc.pushConstants=&pc;
        desc.setLayoutCount=1; desc.setLayouts=&d->descriptors.layout;
        r=isabellCreateGraphicsPipelineResource(d->device,&desc,&d->graphics);
        if (r!=ISABELL_SUCCESS) return r;
        d->frameCount=images.count;
        d->frames=calloc(images.count,sizeof(*d->frames)); d->depths=calloc(images.count,sizeof(*d->depths));
        if (!d->frames || !d->depths) { release_frames(d); return ISABELL_ERROR_OUT_OF_HOST_MEMORY; }
        for (uint32_t i=0;i<images.count;i++) {
            r=isabellCreateDepthImage(d->physical,d->device,images.extent.width,images.extent.height,
                ISABELL_FORMAT_D32_SFLOAT,&d->depths[i]);
            if (r==ISABELL_SUCCESS) r=isabellCreateDepthFramebuffer(d->device,&d->graphics,images.views[i],
                d->depths[i].view,images.extent.width,images.extent.height,&d->frames[i]);
            if (r!=ISABELL_SUCCESS) { release_frames(d); return r; }
        }
    }
    IsabellMat4 view=isabellMatLookAt((IsabellVec3){0,0,12},(IsabellVec3){0,0,-5},(IsabellVec3){0,1,0});
    IsabellMat4 proj=isabellMatPerspective(0.9f,(float)images.extent.width/images.extent.height,0.1f,80);
    d->vp=isabellMatMultiply(proj,view);
    if (!isabellExtractFrustum(&d->vp,&d->frustum)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellCullingBuffers buffers={d->visible.buffer,d->indirect.buffer,0,0};
    r=isabellCmdCullSpheres(cmd,&d->compute,d->descriptors.set,&d->frustum,OBJECTS,&buffers);
    if (r!=ISABELL_SUCCESS) return r;
    const float clear[4]={0.025f,0.035f,0.06f,1};
    isabellCmdBeginColorPass(cmd,&d->graphics,d->frames[index],images.extent.width,images.extent.height,clear);
    isabellCmdBindGraphicsDescriptors(cmd,&d->graphics,0,1,&d->descriptors.set);
    isabellCmdPushConstants(cmd,d->graphics.layout,ISABELL_SHADER_STAGE_VERTEX_BIT,0,sizeof(d->vp),&d->vp);
    isabellCmdBindMesh(cmd,d->vertices.buffer,0,d->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    isabellCmdDrawIndexedIndirectOne(cmd,d->indirect.buffer,0);
    isabellCmdEndColorPass(cmd);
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
static IsabellResult read_count(Demo* d,uint32_t* out) {
    IsabellBufferPool* pool=NULL; IsabellBufferSlice slice={0}; IsabellCommands cmd={0};
    IsabellResult r=isabellCreateBufferPool(d->physical,d->device,sizeof(IsabellDrawIndexedIndirectCommand),
        ISABELL_BUFFER_USAGE_TRANSFER_DST_BIT,&pool);
    if (r==ISABELL_SUCCESS) r=isabellAllocatePoolSlice(pool,sizeof(IsabellDrawIndexedIndirectCommand),4,&slice);
    if (r==ISABELL_SUCCESS) r=isabellCreateCommands(d->device,&cmd);
    if (r==ISABELL_SUCCESS) r=isabellBeginCommands(&cmd);
    if (r==ISABELL_SUCCESS) {
        IsabellBufferMemoryBarrier b={0};
        b.sType=ISABELL_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        b.srcAccessMask=ISABELL_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_TRANSFER_READ_BIT;
        b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=ISABELL_QUEUE_FAMILY_IGNORED;
        b.buffer=d->indirect.buffer; b.size=sizeof(IsabellDrawIndexedIndirectCommand);
        isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_ALL_COMMANDS_BIT,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,
            0,0,NULL,1,&b,0,NULL);
        IsabellBufferCopy copy={0}; copy.size=b.size; copy.dstOffset=slice.offset;
        isabellCmdCopyBuffer(cmd.buffer,d->indirect.buffer,isabellGetPoolBuffer(pool),1,&copy);
        b.buffer=isabellGetPoolBuffer(pool); b.offset=slice.offset;
        b.srcAccessMask=ISABELL_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask=ISABELL_ACCESS_HOST_READ_BIT;
        isabellCmdPipelineBarrier(cmd.buffer,ISABELL_PIPELINE_STAGE_TRANSFER_BIT,ISABELL_PIPELINE_STAGE_HOST_BIT,
            0,0,NULL,1,&b,0,NULL);
        r=isabellEndCommands(&cmd);
    }
    if (r==ISABELL_SUCCESS) r=isabellSubmitCommands(d->device,&cmd);
    if (r==ISABELL_SUCCESS) *out=((IsabellDrawIndexedIndirectCommand*)slice.mapped)->instanceCount;
    isabellDestroyCommands(d->device,&cmd); isabellDestroyBufferPool(pool); return r;
}
int main(int argc,char** argv) {
    if (argc<4) { fprintf(stderr,"Usage: %s cull.comp.spv culled.vert.spv cube.frag.spv [frames]\n",argv[0]); return 1; }
    Demo d={0};
    IsabellResult r=isabellCreateWindow("Isabell GPU culling",800,600,&d.window);
    if (r!=ISABELL_SUCCESS) return 1;
    IsabellWindowImages images;
    r=isabellGetWindowImages(d.window,&images);
    if (r==ISABELL_SUCCESS) { d.device=images.device; d.physical=images.physical; }
    for (int i=0;i<3 && r==ISABELL_SUCCESS;i++) r=load_shader(d.device,argv[i+1],&d.shaders[i]);
    Sphere spheres[OBJECTS];
    for (unsigned i=0;i<OBJECTS;i++)
        spheres[i]=(Sphere){((int)(i%20)-9.5f)*1.5f,((int)((i/20)%20)-9.5f)*1.5f,-(float)(i/400)*5,0.42f};
    IsabellDrawIndexedIndirectCommand draw={36,0,0,0,0};
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(vertices),ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&d.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(indices),ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&d.indices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(spheres),ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT,spheres,&d.spheres);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,OBJECTS*sizeof(uint32_t),ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT,NULL,&d.visible);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(d.physical,d.device,sizeof(draw),
        ISABELL_BUFFER_USAGE_STORAGE_BUFFER_BIT|ISABELL_BUFFER_USAGE_INDIRECT_BUFFER_BIT|ISABELL_BUFFER_USAGE_TRANSFER_SRC_BIT,&draw,&d.indirect);
    IsabellDescriptorSetLayoutBinding bindings[3]={
        {0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT|ISABELL_SHADER_STAGE_VERTEX_BIT,NULL},
        {1,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT|ISABELL_SHADER_STAGE_VERTEX_BIT,NULL},
        {2,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,ISABELL_SHADER_STAGE_COMPUTE_BIT,NULL}};
    if (r==ISABELL_SUCCESS) r=isabellCreateDescriptorResource(d.device,bindings,3,&d.descriptors);
    if (r==ISABELL_SUCCESS) {
        isabellWriteBufferDescriptor(d.device,d.descriptors.set,0,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.spheres.buffer,0,sizeof(spheres));
        isabellWriteBufferDescriptor(d.device,d.descriptors.set,1,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.visible.buffer,0,OBJECTS*sizeof(uint32_t));
        isabellWriteBufferDescriptor(d.device,d.descriptors.set,2,ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER,d.indirect.buffer,0,sizeof(draw));
        IsabellPushConstantRange pc={ISABELL_SHADER_STAGE_COMPUTE_BIT,0,100};
        IsabellComputeDesc desc={0}; desc.shader=d.shaders[0]; desc.setLayoutCount=1;
        desc.setLayouts=&d.descriptors.layout; desc.pushConstantCount=1; desc.pushConstants=&pc;
        r=isabellCreateComputePipelineResource(d.physical,d.device,&desc,&d.compute);
    }
    isabellSetWindowImagesRelease(d.window,release_frames,&d);
    unsigned limit=argc>4?(unsigned)strtoul(argv[4],NULL,10):0,frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(d.window)) {
        r=isabellPresentRecorded(d.window,record,&d);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (limit && ++frames>=limit) break;
    }
    if (d.device) {
        isabellDeviceWaitIdle(d.device->handle);
        if (r==ISABELL_SUCCESS && frames) {
            uint32_t gpu=0,cpu=0;
            r=read_count(&d,&gpu);
            for (unsigned i=0;i<OBJECTS;i++)
                cpu+=isabellFrustumIntersectsSphere(&d.frustum,(IsabellVec3){spheres[i].x,spheres[i].y,spheres[i].z},spheres[i].r);
            printf("Visible GPU %u / %u, CPU %u\n",gpu,OBJECTS,cpu);
            if (r==ISABELL_SUCCESS && gpu!=cpu) r=ISABELL_ERROR_INITIALIZATION_FAILED;
        }
        isabellDestroyComputePipelineResource(d.device,&d.compute);
        isabellDestroyDescriptorResource(d.device,&d.descriptors);
        isabellDestroyBufferResource(d.device,&d.vertices); isabellDestroyBufferResource(d.device,&d.indices);
        isabellDestroyBufferResource(d.device,&d.spheres); isabellDestroyBufferResource(d.device,&d.visible);
        isabellDestroyBufferResource(d.device,&d.indirect);
        for (int i=0;i<3;i++) isabellReleaseShader(d.device,d.shaders[i]);
    }
    isabellDestroyWindow(d.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Culling failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
