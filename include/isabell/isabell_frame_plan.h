#ifndef ISABELL_FRAME_PLAN_H_
#define ISABELL_FRAME_PLAN_H_
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* CPU-side planning helpers. Caller owns all storage. */
typedef struct IsabellFrameTiming {
    double cpuMs,gpuMs;
    int initialized;
} IsabellFrameTiming;
/* Exponential moving average. alpha in (0,1]. GPU samples should be
   associated with the frame that produced them. Returns zero on invalid input. */
int isabellUpdateFrameTiming(IsabellFrameTiming* timing,double cpuMs,double gpuMs,double alpha);
typedef struct IsabellResolutionPolicy {
    float minScale,maxScale,step;
    double targetMs,deadbandMs;
} IsabellResolutionPolicy;
/* Move at most one step per update, based on smoothed GPU time. Scale is
   clamped to policy bounds. Caller controls update frequency. */
float isabellAdjustResolution(float scale,double gpuMs,IsabellResolutionPolicy policy);
/* Account logical allocations against a fixed budget. Release only after
   the GPU has finished using the allocation. This is not a driver VRAM query. */
typedef struct IsabellMemoryBudget { uint64_t limit,used,peak; } IsabellMemoryBudget;
int isabellReserveBudget(IsabellMemoryBudget* budget,uint64_t bytes);
int isabellReleaseBudget(IsabellMemoryBudget* budget,uint64_t bytes);
/* Sort draw items by pipeline, material, then depth. Set transparent to
   nonzero for back-to-front depth within the same pipeline/material group.
   Equal keys retain their original order. */
typedef struct IsabellDrawItem {
    uint32_t pipeline,material,drawId;
    float depth;
} IsabellDrawItem;
/* Scratch must hold count items and must not overlap items. */
int isabellSortDrawItems(IsabellDrawItem* items,IsabellDrawItem* scratch,size_t count,int transparent);
/* Plan aligned ranges in one staging buffer. alignment must be nonzero.
   Returns zero on invalid input or overflow. Empty ranges are permitted. */
int isabellPlanUploadRanges(const uint64_t* sizes,size_t count,uint64_t alignment,
    uint64_t* offsets,uint64_t* total);
#ifdef __cplusplus
}
#endif
#endif
