#include "isabell_occlusion.h"
#include <stdlib.h>
#include <string.h>
IsabellResult isabellCreateOcclusionQueries(const IsabellGraphicsDevice* d,uint32_t count,IsabellOcclusionQueries* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!d || !d->handle || !count || count>SIZE_MAX/sizeof(uint64_t)/2) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellQueryPoolCreateInfo info={0}; info.sType=ISABELL_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    info.queryType=ISABELL_QUERY_TYPE_OCCLUSION; info.queryCount=count;
    IsabellResult r=isabellCreateQueryPool(d->handle,&info,NULL,&out->pool);
    if (r!=ISABELL_SUCCESS) out->pool=ISABELL_NULL_HANDLE;
    else out->count=count;
    return r;
}
void isabellDestroyOcclusionQueries(const IsabellGraphicsDevice* d,IsabellOcclusionQueries* q) {
    if (!q) return;
    if (d && d->handle && q->pool) isabellDestroyQueryPool(d->handle,q->pool,NULL);
    memset(q,0,sizeof(*q));
}
void isabellCmdResetOcclusionQueries(IsabellCommandBuffer cmd,IsabellOcclusionQueries* q,uint64_t revision) {
    if (!cmd || !q || !q->pool) return;
    q->revision=revision; isabellCmdResetQueryPool(cmd,q->pool,0,q->count);
}
void isabellCmdBeginOcclusionQuery(IsabellCommandBuffer cmd,const IsabellOcclusionQueries* q,uint32_t i) {
    if (cmd && q && q->pool && i<q->count) isabellCmdBeginQuery(cmd,q->pool,i,0);
}
void isabellCmdEndOcclusionQuery(IsabellCommandBuffer cmd,const IsabellOcclusionQueries* q,uint32_t i) {
    if (cmd && q && q->pool && i<q->count) isabellCmdEndQuery(cmd,q->pool,i);
}
IsabellResult isabellReadOcclusion(const IsabellGraphicsDevice* d,const IsabellOcclusionQueries* q,
    uint64_t revision,uint8_t* visible,uint32_t count) {
    if (!d || !d->handle || !q || !q->pool || !visible || count!=q->count)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(visible,1,count);
    if (q->revision!=revision) return ISABELL_SUCCESS;
    /* Avoid an allocation on the common small-query path. */
    uint64_t local[256];
    uint64_t* results=count<=128?local:calloc(count,2*sizeof(uint64_t));
    if (results==local) memset(local,0,(size_t)count*2*sizeof(uint64_t));
    if (!results) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    IsabellResult r=isabellGetQueryPoolResults(d->handle,q->pool,0,count,(size_t)count*2*sizeof(uint64_t),
        results,2*sizeof(uint64_t),ISABELL_QUERY_RESULT_64_BIT|ISABELL_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (r==ISABELL_SUCCESS || r==ISABELL_NOT_READY) {
        for (uint32_t i=0;i<count;i++) if (results[2*i+1]) visible[i]=results[2*i]!=0;
        r=ISABELL_SUCCESS;
    }
    if (results!=local) free(results);
    return r;
}
