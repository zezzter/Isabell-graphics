#ifndef ISABELL_VIRTUAL_TEXTURE_H_
#define ISABELL_VIRTUAL_TEXTURE_H_
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellVirtualPage { uint32_t x,y,mip; } IsabellVirtualPage;
typedef struct IsabellPageSlot {
    IsabellVirtualPage page;
    uint64_t lastUsed;
    int occupied;
} IsabellPageSlot;
/* Open-addressed lookup table. Capacity must be a power of two and at
   least twice the slot count. Rebuild after changing slot pages. Entries
   are caller-owned and store slot index + 1. */
int isabellBuildVirtualPageIndex(const IsabellPageSlot* slots,uint32_t count,uint32_t* table,uint32_t capacity);
int isabellFindVirtualPage(const IsabellPageSlot* slots,uint32_t count,const uint32_t* table,
    uint32_t capacity,IsabellVirtualPage page,uint32_t* slot);
/* Caller allocates and zero-initializes slots. Frame numbers must increase.
   Pages requested in the current frame cannot be evicted. The caller uploads
   page data and updates GPU page tables after a successful request. */
int isabellRequestVirtualPage(IsabellPageSlot* slots,uint32_t count,IsabellVirtualPage page,
    uint64_t frame,uint32_t* slot,IsabellVirtualPage* evicted,int* didEvict,int* needsUpload);
#ifdef __cplusplus
}
#endif
#endif
