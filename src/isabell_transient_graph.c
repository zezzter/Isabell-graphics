#include "isabell_transient_graph.h"
#include <stdlib.h>
#include <string.h>
struct IsabellTransientGraph {
    IsabellGraphicsDevice device;
    IsabellImageGraph graph;
    IsabellImagePass passes[64];
    IsabellGraphImageUse uses[64][64];
    IsabellGraphImage images[64];
    IsabellImageResource resources[64];
    IsabellImageArena arena;
    uint32_t map[64],logicalCount,slots;
    IsabellDeviceSize bytes;
};
static int compatible(IsabellTransientImageDesc a,IsabellTransientImageDesc b) {
    return a.width==b.width && a.height==b.height && a.format==b.format;
}
void isabellDestroyTransientGraph(IsabellTransientGraph* g) {
    if (!g) return;
    isabellDestroyImageArena(&g->device,g->resources,g->slots,&g->arena);
    free(g);
}
IsabellResult isabellCreateTransientGraph(IsabellPhysicalDevice p,const IsabellGraphicsDevice* d,
    const IsabellTransientImageDesc* desc,uint32_t ni,const IsabellImagePass* passes,
    uint32_t np,IsabellDeviceSize limit,IsabellTransientGraph** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!p || !d || !d->handle || !desc || !ni || ni>64 || !passes || !np || np>64)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellTransientGraph* g=calloc(1,sizeof(*g));
    if (!g) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    g->device=*d; g->logicalCount=ni;
    uint64_t readers[64]={0}; int writer[64];
    uint32_t first[64],last[64]={0},slotLast[64]={0};
    IsabellTransientImageDesc slotDesc[64];
    IsabellImagePass logical[64];
    for (uint32_t i=0;i<ni;i++) {
        if (!desc[i].width || !desc[i].height || desc[i].format==ISABELL_FORMAT_UNDEFINED) goto invalid;
        writer[i]=-1; first[i]=UINT32_MAX;
    }
    for (uint32_t k=0;k<np;k++) {
        logical[k]=passes[k];
        if (!passes[k].pass.record || passes[k].useCount>ni || (passes[k].useCount && !passes[k].uses)) goto invalid;
        uint64_t seen=0;
        for (uint32_t j=0;j<passes[k].useCount;j++) {
            IsabellGraphImageUse u=passes[k].uses[j]; uint32_t i=u.imageIndex;
            if (i>=ni || (seen & (UINT64_C(1)<<i)) || u.entryState!=u.exitState ||
                (u.entryState!=ISABELL_GRAPH_COLOR && u.entryState!=ISABELL_GRAPH_SAMPLED &&
                 u.entryState!=ISABELL_GRAPH_COPY_SRC)) goto invalid;
            seen|=UINT64_C(1)<<i;
            if (writer[i]>=0) logical[k].pass.dependsOn|=UINT64_C(1)<<writer[i];
            else if (u.entryState!=ISABELL_GRAPH_COLOR) goto invalid;
            if (u.entryState==ISABELL_GRAPH_COLOR) {
                logical[k].pass.dependsOn|=readers[i]; readers[i]=0; writer[i]=(int)k;
            } else readers[i]|=UINT64_C(1)<<k;
        }
    }
    IsabellRenderGraph order;
    IsabellGraphPass deps[64];
    for (uint32_t i=0;i<np;i++) deps[i]=logical[i].pass;
    if (isabellCompileRenderGraph(deps,np,&order)!=ISABELL_SUCCESS) goto invalid;
    for (uint32_t k=0;k<np;k++) {
        const IsabellImagePass* pass=&logical[order.order[k]];
        for (uint32_t j=0;j<pass->useCount;j++) {
            uint32_t i=pass->uses[j].imageIndex;
            if (first[i]==UINT32_MAX) first[i]=k;
            last[i]=k;
        }
    }
    for (uint32_t k=0;k<np;k++) for (uint32_t i=0;i<ni;i++) if (first[i]==k) {
        uint32_t slot=0;
        while (slot<g->slots && (slotLast[slot]>=k || !compatible(slotDesc[slot],desc[i]))) slot++;
        if (slot==g->slots) { slotDesc[slot]=desc[i]; g->slots++; }
        slotLast[slot]=last[i]; g->map[i]=slot;
    }
    for (uint32_t i=0;i<ni;i++) if (first[i]==UINT32_MAX) goto invalid;
    IsabellRenderImageSpec specs[64];
    for (uint32_t i=0;i<g->slots;i++)
        specs[i]=(IsabellRenderImageSpec){slotDesc[i].width,slotDesc[i].height,slotDesc[i].format};
    IsabellResult arenaResult=isabellCreateImageArena(p,d,specs,g->slots,limit,g->resources,&g->arena);
    if (arenaResult!=ISABELL_SUCCESS) {
        /* Some formats do not share a memory type. Preserve the individual
           allocation path on devices with incompatible requirements. */
        if (arenaResult!=ISABELL_ERROR_FEATURE_NOT_PRESENT) {
            isabellDestroyTransientGraph(g); return arenaResult;
        }
        for (uint32_t i=0;i<g->slots;i++) {
            IsabellResult r=isabellCreateRenderImage(p,d,slotDesc[i].width,slotDesc[i].height,slotDesc[i].format,&g->resources[i]);
            if (r!=ISABELL_SUCCESS) { isabellDestroyTransientGraph(g); return r; }
            IsabellMemoryRequirements req;
            isabellGetImageMemoryRequirements(d->handle,g->resources[i].image,&req);
            if (UINT64_MAX-g->bytes<req.size || (limit && (g->bytes>limit || req.size>limit-g->bytes))) {
                isabellDestroyTransientGraph(g); return ISABELL_ERROR_OUT_OF_DEVICE_MEMORY;
            }
            g->bytes+=req.size;
        }
    } else g->bytes=g->arena.bytes;
    for (uint32_t i=0;i<g->slots;i++) {
        g->images[i].image=g->resources[i].image;
        g->images[i].range.aspectMask=ISABELL_IMAGE_ASPECT_COLOR_BIT;
        g->images[i].range.levelCount=1; g->images[i].range.layerCount=1;
    }
    for (uint32_t k=0;k<np;k++) {
        g->passes[k]=logical[k]; g->passes[k].uses=g->uses[k];
        for (uint32_t j=0;j<logical[k].useCount;j++) {
            g->uses[k][j]=logical[k].uses[j];
            g->uses[k][j].imageIndex=g->map[g->uses[k][j].imageIndex];
        }
    }
    IsabellResult r=isabellCompileImageGraph(g->passes,np,g->slots,&g->graph);
    if (r!=ISABELL_SUCCESS) { isabellDestroyTransientGraph(g); return r; }
    *out=g; return ISABELL_SUCCESS;
invalid:
    isabellDestroyTransientGraph(g); return ISABELL_ERROR_INITIALIZATION_FAILED;
}
const IsabellImageResource* isabellGetTransientImage(const IsabellTransientGraph* g,uint32_t i) {
    return g && i<g->logicalCount?&g->resources[g->map[i]]:NULL;
}
IsabellDeviceSize isabellTransientGraphBytes(const IsabellTransientGraph* g) { return g?g->bytes:0; }
uint32_t isabellTransientGraphSlots(const IsabellTransientGraph* g) { return g?g->slots:0; }
IsabellResult isabellRecordTransientGraph(IsabellCommandBuffer cmd,const IsabellTransientGraph* g) {
    if (!g) return ISABELL_ERROR_INITIALIZATION_FAILED;
    return isabellRecordImageGraph(cmd,&g->graph,g->passes,g->images);
}
