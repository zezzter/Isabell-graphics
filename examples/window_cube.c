#include "isabell_window.h"
#include "isabell_scene.h"
#include "isabell_visibility.h"
#include "isabell_images.h"
#include "isabell_resources.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <SDL.h>
#include <string.h>
#ifdef __linux__
#include <glob.h>
#endif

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
    IsabellShaderModule vertex, fragment;
    IsabellBufferResource vertices, indices, indirect;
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
        desc.pushConstantCount=1; desc.pushConstants=&pc;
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
    const float clear[4]={0.025f,0.035f,0.06f,1};
    isabellCmdBeginColorPass(cmd,&c->pipeline,c->frames[index],images.extent.width,images.extent.height,clear);
    isabellCmdBindMesh(cmd,c->vertices.buffer,0,c->indices.buffer,0,ISABELL_INDEX_TYPE_UINT16);
    isabellCmdSceneConstants(cmd,&c->pipeline,&mvp,&model);
    if (c->indirect.buffer) isabellCmdDrawIndexedIndirectOne(cmd,c->indirect.buffer,0);
    else isabellCmdDrawIndexedMesh(cmd,36);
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


typedef struct Telemetry {
    char name[256], sysfs[256];
    Uint64 start;
    unsigned frames;
} Telemetry;

#ifdef __linux__
static int read_number(const char* base, const char* key, unsigned long long* value) {
    char path[512];
    snprintf(path,sizeof(path),"%s/%s",base,key);
    FILE* f=fopen(path,"r");
    if (!f) return 0;
    int ok=fscanf(f,"%llu",value)==1;
    fclose(f); return ok;
}
static int read_hex(const char* path, unsigned* value) {
    FILE* f=fopen(path,"r");
    if (!f) return 0;
    int ok=fscanf(f,"%x",value)==1;
    fclose(f); return ok;
}
#endif
static void telemetry_init(Telemetry* t, IsabellPhysicalDevice physical) {
    IsabellPhysicalDeviceProperties props;
    isabellGetPhysicalDeviceProperties(physical,&props);
    snprintf(t->name,sizeof(t->name),"%s",props.deviceName);
#ifdef __linux__
    glob_t paths={0};
    if (!glob("/sys/class/drm/card[0-9]*/device",0,NULL,&paths)) {
        unsigned matches=0;
        for (size_t i=0;i<paths.gl_pathc;i++) {
            const char* path=paths.gl_pathv[i];
            const char* card=strrchr(path,'/');
            if (!card) continue;
            size_t n=(size_t)(card-path);
            const char* name=path+strlen("/sys/class/drm/");
            unsigned cardId,vendor,device; char extra, file[512];
            if (sscanf(name,"card%u/device%c",&cardId,&extra)!=1) continue;
            snprintf(file,sizeof(file),"%s/vendor",path);
            if (!read_hex(file,&vendor)) continue;
            snprintf(file,sizeof(file),"%s/device",path);
            if (!read_hex(file,&device)) continue;
            if (vendor==props.vendorID && device==props.deviceID) {
                ++matches;
                if (n<sizeof(t->sysfs)) snprintf(t->sysfs,sizeof(t->sysfs),"%s",path);
            }
        }
        if (matches!=1) t->sysfs[0]=0;
    }
    globfree(&paths);
#endif
    t->start=SDL_GetPerformanceCounter();
}
static void telemetry_frame(Telemetry* t, IsabellWindow* window) {
    ++t->frames;
    Uint64 now=SDL_GetPerformanceCounter(), freq=SDL_GetPerformanceFrequency();
    double seconds=(double)(now-t->start)/(double)freq;
    if (seconds<1.0) return;
    char gpu[64]="N/A", vram[96]="N/A", title[512];
#ifdef __linux__
    unsigned long long busy,used,total;
    if (t->sysfs[0] && read_number(t->sysfs,"gpu_busy_percent",&busy))
        snprintf(gpu,sizeof(gpu),"%llu%%",busy);
    if (t->sysfs[0] && read_number(t->sysfs,"mem_info_vram_used",&used)) {
        if (read_number(t->sysfs,"mem_info_vram_total",&total))
            snprintf(vram,sizeof(vram),"%.0f / %.0f MiB",used/1048576.0,total/1048576.0);
        else snprintf(vram,sizeof(vram),"%.0f MiB",used/1048576.0);
    }
#endif
    snprintf(title,sizeof(title),"Isabell 3D | %.1f FPS | %s | GPU %s | VRAM %s",
        t->frames/seconds,t->name,gpu,vram);
    isabellSetWindowTitle(window,title);
    fprintf(stdout,"%s\n",title); fflush(stdout);
    t->frames=0; t->start=now;
}

int main(int argc,char** argv) {
    if (argc<3) { fprintf(stderr,"Usage: %s cube.vert.spv cube.frag.spv [frames]\n",argv[0]); return 1; }
    Cube c={0};
    IsabellResult r=isabellCreateWindow("Isabell 3D cube",800,600,&c.window);
    if (r!=ISABELL_SUCCESS) { fprintf(stderr,"Window failed: %d\n",r); return 1; }
    IsabellWindowImages images;
    r=isabellGetWindowImages(c.window,&images);
    if (r==ISABELL_SUCCESS) {
        c.device=images.device; c.physical=images.physical;
        r=load_shader(c.device,argv[1],&c.vertex);
    }
    if (r==ISABELL_SUCCESS) r=load_shader(c.device,argv[2],&c.fragment);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(c.physical,c.device,sizeof(vertices),
        ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,vertices,&c.vertices);
    if (r==ISABELL_SUCCESS) r=isabellCreateBufferResource(c.physical,c.device,sizeof(indices),
        ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&c.indices);
    if (r==ISABELL_SUCCESS && argc>4 && strcmp(argv[4],"indirect")==0) {
        IsabellDrawIndexedIndirectCommand draw={36,1,0,0,0};
        r=isabellCreateBufferResource(c.physical,c.device,sizeof(draw),ISABELL_BUFFER_USAGE_INDIRECT_BUFFER_BIT,&draw,&c.indirect);
    }
    isabellSetWindowImagesRelease(c.window,release_frames,&c);
    Telemetry telemetry={0};
    if (c.device) telemetry_init(&telemetry,c.physical);
    unsigned limit=argc>3?(unsigned)strtoul(argv[3],NULL,10):0, frames=0;
    while (r==ISABELL_SUCCESS && isabellPollWindow(c.window)) {
        r=isabellPresentRecorded(c.window,record_cube,&c);
        if (r==ISABELL_ERROR_OUT_OF_DATE_KHR || r==ISABELL_SUBOPTIMAL_KHR) { r=ISABELL_SUCCESS; continue; }
        if (r!=ISABELL_SUCCESS) break;
        telemetry_frame(&telemetry,c.window);
        if (++frames && limit && frames>=limit) break;
    }
    if (c.device) {
        isabellDeviceWaitIdle(c.device->handle);
        isabellDestroyBufferResource(c.device,&c.vertices); isabellDestroyBufferResource(c.device,&c.indices);
        isabellDestroyBufferResource(c.device,&c.indirect);
        isabellReleaseShader(c.device,c.vertex); isabellReleaseShader(c.device,c.fragment);
    }
    isabellDestroyWindow(c.window);
    if (r!=ISABELL_SUCCESS) fprintf(stderr,"Cube failed: %d\n",r);
    return r==ISABELL_SUCCESS?0:1;
}
