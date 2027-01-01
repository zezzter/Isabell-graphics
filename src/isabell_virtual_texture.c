#include "isabell_virtual_texture.h"
static int same(IsabellVirtualPage a,IsabellVirtualPage b) {
    return a.x==b.x && a.y==b.y && a.mip==b.mip;
}
int isabellRequestVirtualPage(IsabellPageSlot* slots,uint32_t count,IsabellVirtualPage page,
    uint64_t frame,uint32_t* slot,IsabellVirtualPage* evicted,int* didEvict,int* upload) {
    if (!slots || !count || !slot || !evicted || !didEvict || !upload) return 0;
    *didEvict=0; *upload=0;
    uint32_t freeSlot=count,old=count;
    for (uint32_t i=0;i<count;i++) {
        if (slots[i].occupied && same(slots[i].page,page)) {
            slots[i].lastUsed=frame; *slot=i; return 1;
        }
        if (!slots[i].occupied && freeSlot==count) freeSlot=i;
        if (slots[i].occupied && slots[i].lastUsed<frame &&
            (old==count || slots[i].lastUsed<slots[old].lastUsed)) old=i;
    }
    uint32_t i=freeSlot!=count?freeSlot:old;
    if (i==count) return 0;
    if (slots[i].occupied) { *didEvict=1; *evicted=slots[i].page; }
    slots[i]=(IsabellPageSlot){page,frame,1}; *slot=i; *upload=1; return 1;
}
