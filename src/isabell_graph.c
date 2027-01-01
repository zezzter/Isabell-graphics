#include "isabell_graph.h"
#include <stdlib.h>
#include <string.h>

IsabellResult isabellCompileRenderGraph(const IsabellGraphPass* passes,uint32_t count,IsabellRenderGraph* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!passes || !count || count>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint64_t valid=count==64?UINT64_MAX:((UINT64_C(1)<<count)-1), done=0;
    for (uint32_t i=0;i<count;i++)
        if (!passes[i].record || (passes[i].dependsOn & ~valid)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (uint32_t k=0;k<count;k++) {
        uint32_t i=0;
        while (i<count && ((done & (UINT64_C(1)<<i)) || (passes[i].dependsOn & ~done))) ++i;
        if (i==count) { memset(out,0,sizeof(*out)); return ISABELL_ERROR_INITIALIZATION_FAILED; }
        out->order[k]=i; done |= UINT64_C(1)<<i;
    }
    out->count=count; return ISABELL_SUCCESS;
}
IsabellResult isabellRecordRenderGraph(IsabellCommandBuffer cmd,const IsabellRenderGraph* graph,const IsabellGraphPass* passes) {
    if (!cmd || !graph || !passes || !graph->count || graph->count>64) return ISABELL_ERROR_INITIALIZATION_FAILED;
    for (uint32_t k=0;k<graph->count;k++) {
        uint32_t i=graph->order[k];
        if (i>=graph->count || !passes[i].record) return ISABELL_ERROR_INITIALIZATION_FAILED;
        IsabellResult r=passes[i].record(cmd,passes[i].data);
        if (r!=ISABELL_SUCCESS) return r;
    }
    return ISABELL_SUCCESS;
}
IsabellResult isabellCreateGpuTimer(IsabellPhysicalDevice physical,const IsabellGraphicsDevice* d,IsabellGpuTimer* out) {
    if (!out) return ISABELL_ERROR_INITIALIZATION_FAILED;
    memset(out,0,sizeof(*out));
    if (!physical || !d || !d->handle) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellPhysicalDeviceProperties props;
    isabellGetPhysicalDeviceProperties(physical,&props);
    uint32_t n=0; isabellGetPhysicalDeviceQueueFamilyProperties(physical,&n,NULL);
    if (d->graphicsQueueFamily>=n || props.limits.timestampPeriod<=0) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellQueueFamilyProperties* q=calloc(n,sizeof(*q));
    if (!q) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    isabellGetPhysicalDeviceQueueFamilyProperties(physical,&n,q);
    uint32_t bits=q[d->graphicsQueueFamily].timestampValidBits; free(q);
    if (!bits) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    IsabellQueryPoolCreateInfo info={0};
    info.sType=ISABELL_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO; info.queryType=ISABELL_QUERY_TYPE_TIMESTAMP; info.queryCount=2;
    IsabellResult r=isabellCreateQueryPool(d->handle,&info,NULL,&out->pool);
    if (r!=ISABELL_SUCCESS) { out->pool=ISABELL_NULL_HANDLE; return r; }
    out->nanosecondsPerTick=props.limits.timestampPeriod; out->validBits=bits; return r;
}
void isabellDestroyGpuTimer(const IsabellGraphicsDevice* d,IsabellGpuTimer* t) {
    if (!t) return;
    if (d && d->handle && t->pool) isabellDestroyQueryPool(d->handle,t->pool,NULL);
    memset(t,0,sizeof(*t));
}
void isabellCmdBeginGpuTimer(IsabellCommandBuffer cmd,const IsabellGpuTimer* t) {
    if (!cmd || !t || !t->pool) return;
    isabellCmdResetQueryPool(cmd,t->pool,0,2);
    isabellCmdWriteTimestamp(cmd,ISABELL_PIPELINE_STAGE_TOP_OF_PIPE_BIT,t->pool,0);
}
void isabellCmdEndGpuTimer(IsabellCommandBuffer cmd,const IsabellGpuTimer* t) {
    if (cmd && t && t->pool) isabellCmdWriteTimestamp(cmd,ISABELL_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,t->pool,1);
}
IsabellResult isabellReadGpuTimer(const IsabellGraphicsDevice* d,const IsabellGpuTimer* t,double* ms) {
    if (!d || !d->handle || !t || !t->pool || !ms || !t->validBits || t->validBits>64)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint64_t values[2];
    IsabellResult r=isabellGetQueryPoolResults(d->handle,t->pool,0,2,sizeof(values),values,sizeof(uint64_t),ISABELL_QUERY_RESULT_64_BIT);
    if (r!=ISABELL_SUCCESS) return r;
    uint64_t delta=values[1]-values[0];
    if (t->validBits<64) delta &= (UINT64_C(1)<<t->validBits)-1;
    *ms=(double)delta*t->nanosecondsPerTick/1000000.0; return ISABELL_SUCCESS;
}
