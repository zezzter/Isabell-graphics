#ifndef ISABELL_REFLECTION_H_
#define ISABELL_REFLECTION_H_
#include "isabell_runtime.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellReflectedBinding {
    uint32_t set,binding,count;
    IsabellDescriptorType type;
    IsabellShaderStageFlags stages;
} IsabellReflectedBinding;
/* Reflect fixed-size descriptor arrays in a single-entry-stage SPIR-V module.
   Passing NULL for bindings queries the required count. Runtime arrays and
   unsupported descriptor kinds return FEATURE_NOT_PRESENT. Push constants and
   vertex attributes are outside this API. */
IsabellResult isabellReflectBindings(const uint32_t* words,size_t wordCount,
    IsabellReflectedBinding* bindings,uint32_t* count);
/* Merge matching set/binding pairs across stages. Conflicting types or counts
   fail. Input and output may not overlap. */
IsabellResult isabellMergeBindings(const IsabellReflectedBinding* a,uint32_t na,
    const IsabellReflectedBinding* b,uint32_t nb,IsabellReflectedBinding* out,uint32_t* count);
#ifdef __cplusplus
}
#endif
#endif
