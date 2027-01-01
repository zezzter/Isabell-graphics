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
/* Caller allocates and zero-initializes slots. Frame numbers must increase.
   Pages requested in the current frame cannot be evicted. The caller uploads
   page data and updates GPU page tables after a successful request. */
int isabellRequestVirtualPage(IsabellPageSlot* slots,uint32_t count,IsabellVirtualPage page,
    uint64_t frame,uint32_t* slot,IsabellVirtualPage* evicted,int* didEvict,int* needsUpload);
#ifdef __cplusplus
}
#endif
#endif
