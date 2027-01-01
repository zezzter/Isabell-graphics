#include "isabell_reflection.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
typedef struct Node {
    uint32_t op,a,b,c,d,e,set,binding,flags;
} Node;
enum { HAS_SET=1,HAS_BIND=2,BLOCK=4,BUFFER_BLOCK=8 };
static IsabellShaderStageFlags stage(uint32_t model) {
    switch(model) {
    case 0:return ISABELL_SHADER_STAGE_VERTEX_BIT;
    case 1:return ISABELL_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
    case 2:return ISABELL_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
    case 3:return ISABELL_SHADER_STAGE_GEOMETRY_BIT;
    case 4:return ISABELL_SHADER_STAGE_FRAGMENT_BIT;
    case 5:return ISABELL_SHADER_STAGE_COMPUTE_BIT;
    default:return 0;
    }
}
static int idok(uint32_t id,uint32_t bound) { return id && id<bound; }
static IsabellResult descriptor(Node* n,uint32_t bound,uint32_t var,IsabellReflectedBinding* out) {
    uint32_t ptr=n[var].a,storage=n[var].b;
    if (!idok(ptr,bound) || n[ptr].op!=32) return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t t=n[ptr].b, count=1;
    for (unsigned depth=0;depth<32;depth++) {
        if (!idok(t,bound)) return ISABELL_ERROR_INITIALIZATION_FAILED;
        if (n[t].op==29) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        if (n[t].op!=28) break;
        uint32_t len=n[t].b;
        if (!idok(len,bound) || n[len].op!=43 || !n[len].a || count>UINT32_MAX/n[len].a)
            return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        count*=n[len].a; t=n[t].a;
        if (depth==31) return ISABELL_ERROR_INITIALIZATION_FAILED;
    }
    if (!idok(t,bound)) return ISABELL_ERROR_INITIALIZATION_FAILED;
    IsabellDescriptorType type;
    if (storage==12 && n[t].op==30) type=ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    else if (storage==2 && n[t].op==30 && (n[t].flags&(BLOCK|BUFFER_BLOCK)))
        type=(n[t].flags&BUFFER_BLOCK)?ISABELL_DESCRIPTOR_TYPE_STORAGE_BUFFER:ISABELL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    else if (storage==0 && n[t].op==26) type=ISABELL_DESCRIPTOR_TYPE_SAMPLER;
    else if (storage==0 && n[t].op==27) type=ISABELL_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    else if (storage==0 && n[t].op==25) {
        /* a=dimension, b=sampled operand */
        if (n[t].a==5 || n[t].a==6 || !n[t].b) return ISABELL_ERROR_FEATURE_NOT_PRESENT;
        type=n[t].b==2?ISABELL_DESCRIPTOR_TYPE_STORAGE_IMAGE:ISABELL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    } else return ISABELL_ERROR_FEATURE_NOT_PRESENT;
    out->set=n[var].set; out->binding=n[var].binding; out->count=count; out->type=type;
    return ISABELL_SUCCESS;
}
IsabellResult isabellReflectBindings(const uint32_t* w,size_t len,IsabellReflectedBinding* out,uint32_t* count) {
    if (!count || !w || len<5 || w[0]!=0x07230203 || !w[3] || w[3]>1048576)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t cap=out?*count:0, bound=w[3], total=0;
    *count=0;
    Node* n=calloc(bound,sizeof(*n));
    if (!n) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    IsabellResult result=ISABELL_SUCCESS;
    IsabellShaderStageFlags stages=0;
    for (size_t i=5;i<len;) {
        uint32_t words=w[i]>>16, op=w[i]&65535, id=0;
        if (!words || words>len-i) { result=ISABELL_ERROR_INITIALIZATION_FAILED; goto done; }
        const uint32_t* p=w+i;
        if (op==15 && words>=4) {
            IsabellShaderStageFlags s=stage(p[1]);
            if (!s || (stages && stages!=s)) { result=ISABELL_ERROR_FEATURE_NOT_PRESENT; goto done; }
            stages=s;
        } else if (op==71 && words>=3 && idok(p[1],bound)) {
            Node* v=&n[p[1]];
            if (p[2]==2) v->flags|=BLOCK;
            if (p[2]==3) v->flags|=BUFFER_BLOCK;
            if (p[2]==33 && words>=4) {v->binding=p[3];v->flags|=HAS_BIND;}
            if (p[2]==34 && words>=4) {v->set=p[3];v->flags|=HAS_SET;}
        } else if ((op==25 && words>=9) || (op==26 && words>=2) ||
                   (op==27 && words>=3) || (op==28 && words>=4) ||
                   (op==29 && words>=3) || (op==30 && words>=2) ||
                   (op==32 && words>=4)) {
            id=p[1]; if (!idok(id,bound)) { result=ISABELL_ERROR_INITIALIZATION_FAILED; goto done; }
            n[id].op=op;
            if (op==25) { n[id].a=p[3]; n[id].b=p[7]; }
            if (op==28) { n[id].a=p[2]; n[id].b=p[3]; }
            if (op==32) { n[id].a=p[2]; n[id].b=p[3]; }
        } else if (op==43 && words==4 && idok(p[2],bound)) {
            n[p[2]].op=op; n[p[2]].a=p[3];
        } else if (op==59 && words>=4 && idok(p[2],bound)) {
            n[p[2]].op=op; n[p[2]].a=p[1]; n[p[2]].b=p[3];
        }
        i+=words;
    }
    if (!stages) { result=ISABELL_ERROR_INITIALIZATION_FAILED; goto done; }
    for (uint32_t i=1;i<bound;i++) if (n[i].op==59 && (n[i].flags&(HAS_SET|HAS_BIND))) {
        if ((n[i].flags&(HAS_SET|HAS_BIND))!=(HAS_SET|HAS_BIND)) { result=ISABELL_ERROR_INITIALIZATION_FAILED; goto done; }
        IsabellReflectedBinding b={0};
        result=descriptor(n,bound,i,&b);
        if (result!=ISABELL_SUCCESS) goto done;
        b.stages=stages;
        if (out && total<cap) out[total]=b;
        total++;
    }
    *count=total;
    if (out && total>cap) result=ISABELL_INCOMPLETE;
done:
    free(n); return result;
}
IsabellResult isabellMergeBindings(const IsabellReflectedBinding* a,uint32_t na,
    const IsabellReflectedBinding* b,uint32_t nb,IsabellReflectedBinding* out,uint32_t* count) {
    if (!count || (na&&!a) || (nb&&!b) || (uint64_t)na+nb>UINT32_MAX)
        return ISABELL_ERROR_INITIALIZATION_FAILED;
    uint32_t cap=out?*count:0,n=0;
    /* Temporary storage allows accurate size queries and conflict checking. */
    size_t total=(size_t)na+nb;
    if (total>SIZE_MAX/sizeof(IsabellReflectedBinding)) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    IsabellReflectedBinding* tmp=total?malloc(total*sizeof(*tmp)):NULL;
    if (total&&!tmp) return ISABELL_ERROR_OUT_OF_HOST_MEMORY;
    for (size_t i=0;i<total;i++) {
        IsabellReflectedBinding v=i<na?a[i]:b[i-na];
        uint32_t j=0;
        while (j<n && (tmp[j].set!=v.set || tmp[j].binding!=v.binding)) j++;
        if (j==n) tmp[n++]=v;
        else if (tmp[j].type!=v.type || tmp[j].count!=v.count) { free(tmp); *count=0; return ISABELL_ERROR_INITIALIZATION_FAILED; }
        else tmp[j].stages|=v.stages;
    }
    if (out && cap) memcpy(out,tmp,(cap<n?cap:n)*sizeof(*tmp));
    free(tmp); *count=n;
    return out && cap<n?ISABELL_INCOMPLETE:ISABELL_SUCCESS;
}
