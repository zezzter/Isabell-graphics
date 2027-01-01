#include "isabell_virtual_texture.h"
static int same(IsabellVirtualPage a,IsabellVirtualPage b) {
    return a.x==b.x && a.y==b.y && a.mip==b.mip;
}
static uint32_t page_hash(IsabellVirtualPage p) {
    uint32_t h=p.x*0x9e3779b9u ^ p.y*0x85ebca6bu ^ p.mip*0xc2b2ae35u;
    h^=h>>16; h*=0x7feb352du; h^=h>>15; return h;
}
static int valid_table(uint32_t count,uint32_t cap) {
    return cap && !(cap&(cap-1)) && count<=cap/2;
}
int isabellBuildVirtualPageIndex(const IsabellPageSlot* slots,uint32_t count,uint32_t* table,uint32_t cap) {
    if (!slots || !table || !valid_table(count,cap)) return 0;
    for (uint32_t i=0;i<cap;i++) table[i]=0;
    for (uint32_t i=0;i<count;i++) if (slots[i].occupied) {
        uint32_t at=page_hash(slots[i].page)&(cap-1);
        while (table[at]) {
            if (same(slots[table[at]-1].page,slots[i].page)) return 0;
            at=(at+1)&(cap-1);
        }
        table[at]=i+1;
    }
    return 1;
}
int isabellFindVirtualPage(const IsabellPageSlot* slots,uint32_t count,const uint32_t* table,
    uint32_t cap,IsabellVirtualPage page,uint32_t* slot) {
    if (!slots || !table || !slot || !valid_table(count,cap)) return 0;
    uint32_t at=page_hash(page)&(cap-1);
    for (uint32_t n=0;n<cap;n++,at=(at+1)&(cap-1)) {
        uint32_t entry=table[at];
        if (!entry || entry>count) return 0;
        uint32_t i=entry-1;
        if (slots[i].occupied && same(slots[i].page,page)) { *slot=i; return 1; }
    }
    return 0;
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
