#ifndef ISABELL_DRACO_H_
#define ISABELL_DRACO_H_
#include "isabell_meshopt.h"
#include "isabell/isabell_gltf.h"
#ifdef __cplusplus
extern "C" {
#endif
#ifdef ISABELL_HAS_DRACO
int isabellDecodeDraco(const cgltf_primitive* source,IsabellGltfPrimitive* out);
int isabellDracoHas(const cgltf_primitive* source,cgltf_attribute_type type);
#endif
#ifdef __cplusplus
}
#endif
#endif
