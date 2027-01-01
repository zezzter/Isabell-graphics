#ifndef ISABELL_GLTF_RUNTIME_H_
#define ISABELL_GLTF_RUNTIME_H_
#include "isabell_gltf.h"
#include "isabell_gltf_scene.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellGltfPlayer IsabellGltfPlayer;
/* The scene must outlive the player. Each player owns its evaluation buffers. */
IsabellGltfPlayer* isabellCreateGltfPlayer(const IsabellGltfScene* scene);
void isabellDestroyGltfPlayer(IsabellGltfPlayer* player);
/* Clip -1 selects rest pose. Negative speed plays backwards. A positive fade
   advances both clips. A second fade during an active fade returns 0. */
int isabellPlayGltfClip(IsabellGltfPlayer* player,int32_t clip,float speed,int loop,float fadeSeconds);
/* Advance by nonnegative seconds. Zero refreshes the output after a play call. */
int isabellUpdateGltfPlayer(IsabellGltfPlayer* player,float deltaSeconds);
/* Borrowed arrays remain valid until the player is destroyed. */
const IsabellMat4* isabellGltfPlayerWorld(const IsabellGltfPlayer* player);
const float* isabellGltfPlayerMorphWeights(const IsabellGltfPlayer* player,uint32_t node,size_t* count);
int isabellGltfNodePrimitiveRange(const IsabellGltfScene* scene,const IsabellGltfAsset* asset,
    uint32_t node,size_t* first,size_t* count);
typedef struct IsabellGltfBounds { float min[3],max[3]; } IsabellGltfBounds;
/* Compute a world-space AABB from base or morphed vertices. Optional mesh-local
   skin matrices are applied first. The world matrix must be affine. */
int isabellGltfWorldBounds(const IsabellGltfPrimitive* primitive,const IsabellGltfVertex* vertices,
    const IsabellMat4* skin,size_t skinCount,const IsabellMat4* world,IsabellGltfBounds* bounds);
#ifdef __cplusplus
}
#endif
#endif
