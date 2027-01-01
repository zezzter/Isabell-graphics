#include "isabell_batch.h"
#include "isabell_pool.h"
#include "isabell_resources.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

struct IsabellQuadBatch {
    IsabellBufferPool* pool;
    IsabellBufferSlice slice;
    IsabellBufferResource indices;
    uint32_t count, capacity;
    IsabellIndexType indexType;
};

void isabellDestroyQuadBatch(const IsabellGraphicsDevice* d, IsabellQuadBatch* b) {
    if (!b) return;
    isabellDestroyBufferResource(d,&b->indices);
    isabellDestroyBufferPool(b->pool);
    free(b);
}
IsabellResult isabellCreateQuadBatch(IsabellPhysicalDevice physical, const IsabellGraphicsDevice* d,
    uint32_t capacity, IsabellQuadBatch** out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    *out=NULL;
    if (!physical || !d || !d->handle || !capacity || capacity > UINT32_MAX/6 ||
        (uint64_t)capacity*6*(capacity<=16384?sizeof(uint16_t):sizeof(uint32_t))>SIZE_MAX ||
        (uint64_t)capacity*4*sizeof(IsabellBatchVertex)>SIZE_MAX)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellQuadBatch* b=calloc(1,sizeof(*b));
    if (!b) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    b->capacity=capacity;
    IsabellDeviceSize bytes=(IsabellDeviceSize)capacity*4*sizeof(IsabellBatchVertex);
    IsabellResult r=isabellCreateBufferPool(physical,d,bytes,ISABELL_BUFFER_USAGE_VERTEX_BUFFER_BIT,&b->pool);
    if (r!=ISABELL_SUCCESS) goto fail;
    r=isabellAllocatePoolSlice(b->pool,bytes,4,&b->slice);
    if (r!=ISABELL_SUCCESS) goto fail;
    /* Four vertices per quad fit in 16 bits through vertex 65535. */
    int compact=capacity<=16384;
    b->indexType=compact?ISABELL_INDEX_TYPE_UINT16:ISABELL_INDEX_TYPE_UINT32;
    size_t indexBytes=(size_t)capacity*6*(compact?sizeof(uint16_t):sizeof(uint32_t));
    void* indices=malloc(indexBytes);
    if (!indices) { r=ISABELL_ERROR_OUT_OF_HOST_MEMORY; goto fail; }
    if (compact) {
        uint16_t* dst=indices;
        for (uint32_t q=0;q<capacity;q++) {
            uint16_t v=(uint16_t)(q*4);
            uint16_t quad[6]={v,(uint16_t)(v+1),(uint16_t)(v+2),(uint16_t)(v+2),(uint16_t)(v+3),v};
            memcpy(dst+(size_t)q*6,quad,sizeof(quad));
        }
    } else {
        uint32_t* dst=indices;
        for (uint32_t q=0;q<capacity;q++) {
            uint32_t v=q*4;
            uint32_t quad[6]={v,v+1,v+2,v+2,v+3,v};
            memcpy(dst+(size_t)q*6,quad,sizeof(quad));
        }
    }
    r=isabellCreateBufferResource(physical,d,indexBytes,ISABELL_BUFFER_USAGE_INDEX_BUFFER_BIT,indices,&b->indices);
    free(indices);
    if (r!=ISABELL_SUCCESS) goto fail;
    *out=b; return ISABELL_SUCCESS;
fail:
    isabellDestroyQuadBatch(d,b); return r;
}
void isabellBeginQuadBatch(IsabellQuadBatch* b) { if (b) b->count=0; }
int isabellAddQuad(IsabellQuadBatch* b, const IsabellBatchVertex corners[4]) {
    if (!b || !corners || b->count>=b->capacity) return 0;
    IsabellBatchVertex* dst=b->slice.mapped;
    memcpy(dst+(size_t)b->count*4,corners,4*sizeof(*corners));
    ++b->count; return 1;
}
void isabellCmdDrawQuadBatch(IsabellCommandBuffer cmd, const IsabellQuadBatch* b) {
    if (!cmd || !b || !b->count) return;
    IsabellBuffer v=isabellGetPoolBuffer(b->pool);
    isabellCmdBindVertexBuffers(cmd,0,1,&v,&b->slice.offset);
    isabellCmdBindIndexBuffer(cmd,b->indices.buffer,0,b->indexType);
    isabellCmdDrawIndexed(cmd,b->count*6,1,0,0,0);
}
