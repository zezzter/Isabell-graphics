#ifndef ISABELL_GLTF_H_
#define ISABELL_GLTF_H_
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellGltfVertex { float position[3],normal[3],uv[2]; } IsabellGltfVertex;
typedef struct IsabellGltfMorphTarget {
    /* Optional per-vertex deltas. Tangents contain xyz deltas only. */
    float (*positions)[3], (*normals)[3], (*tangents)[3];
} IsabellGltfMorphTarget;
typedef struct IsabellGltfPrimitive {
    IsabellGltfVertex* vertices;
    uint32_t* indices;
    /* Optional four-influence skin attributes, one entry per vertex. */
    uint32_t (*joints)[4];
    float (*weights)[4];
    IsabellGltfMorphTarget* morphTargets;
    size_t morphTargetCount;
    uint32_t vertexCount,indexCount;
    int32_t material; /* -1 means default */
} IsabellGltfPrimitive;
typedef struct IsabellGltfMaterial {
    float baseColor[4],metallic,roughness,normalScale,occlusionStrength;
    int32_t baseColorImage,normalImage,metalRoughImage,occlusionImage; /* image indices or -1 */
    int doubleSided;
} IsabellGltfMaterial;
typedef struct IsabellGltfImage {
    char* uri; /* relative to source file, or data URI */
    char* mimeType;
    unsigned char* data; /* encoded bytes for bufferView images */
    size_t size;
} IsabellGltfImage;
typedef struct IsabellGltfAsset {
    IsabellGltfPrimitive* primitives; size_t primitiveCount;
    IsabellGltfMaterial* materials; size_t materialCount;
    IsabellGltfImage* images; size_t imageCount;
} IsabellGltfAsset;
/* Load triangle mesh primitives from .gltf or .glb. Meshes are in local space.
   Scene hierarchy and animation are loaded separately with isabellLoadGltfScene.
   Four joint indices and weights, morph deltas and EXT_meshopt_compression
   are imported when present. Draco is supported when built with its development
   library. Texture transforms are not imported. External buffer files are loaded relative to path.
   Images remain encoded. Returns 1 on success, 0 on failure. */
int isabellLoadGltf(const char* path,IsabellGltfAsset* out);
/* Apply position and normal morph deltas into a separate vertex buffer.
   Tangent deltas remain available on the targets for tangent-aware renderers. */
int isabellApplyGltfMorphs(const IsabellGltfPrimitive* primitive,const float* weights,
    size_t weightCount,IsabellGltfVertex* vertices,size_t capacity);
void isabellDestroyGltf(IsabellGltfAsset* asset);
#ifdef __cplusplus
}
#endif
#endif
