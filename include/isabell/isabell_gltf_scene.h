#ifndef ISABELL_GLTF_SCENE_H_
#define ISABELL_GLTF_SCENE_H_
#include "isabell_world.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct IsabellGltfNode {
    int32_t parent,mesh,skin;
    size_t morphWeightCount;
    float* morphWeights; /* Node override or mesh defaults. */
    int hasMatrix;
    IsabellJointPose pose;
    IsabellMat4 matrix;
} IsabellGltfNode;
typedef struct IsabellGltfSkin {
    size_t jointCount;
    uint32_t* joints;
    IsabellMat4* inverseBind;
} IsabellGltfSkin;
typedef enum IsabellTrackPath { ISABELL_TRACK_TRANSLATION, ISABELL_TRACK_ROTATION, ISABELL_TRACK_SCALE, ISABELL_TRACK_WEIGHTS } IsabellTrackPath;
typedef enum IsabellTrackInterpolation { ISABELL_TRACK_STEP, ISABELL_TRACK_LINEAR, ISABELL_TRACK_CUBIC } IsabellTrackInterpolation;
typedef struct IsabellAnimationTrack {
    uint32_t node;
    IsabellTrackPath path;
    IsabellTrackInterpolation interpolation;
    size_t keyCount,componentCount;
    float* times;
    /* Cubic keys contain in tangent, value, out tangent. */
    float* values;
} IsabellAnimationTrack;
typedef struct IsabellAnimationClip {
    size_t trackCount;
    IsabellAnimationTrack* tracks;
    float duration;
} IsabellAnimationClip;
typedef struct IsabellGltfScene {
    size_t nodeCount,skinCount,clipCount,meshCount;
    IsabellGltfNode* nodes;
    IsabellGltfSkin* skins;
    IsabellAnimationClip* clips;
    uint32_t* order;
    uint32_t* meshFirstPrimitive;
} IsabellGltfScene;
/* Loads node hierarchy, skin bindings and TRS/morph animation tracks. Mesh indices
   reference glTF meshes; meshFirstPrimitive maps them to isabellLoadGltf's
   flattened primitive array. */
int isabellLoadGltfScene(const char* path,IsabellGltfScene* out);
void isabellDestroyGltfScene(IsabellGltfScene* scene);
/* Caller supplies nodeCount poses and world matrices. A negative clip selects
   the rest pose. Looping wraps time by clip duration. */
int isabellEvaluateGltfScene(const IsabellGltfScene* scene,int32_t clip,float time,int loop,
    IsabellJointPose* poses,IsabellMat4* world,size_t capacity);
/* Evaluate a node's morph weights independently of its TRS pose.
   A negative clip selects the node/mesh defaults. */
int isabellEvaluateGltfMorphWeights(const IsabellGltfScene* scene,int32_t clip,float time,
    int loop,uint32_t node,float* weights,size_t capacity);
/* Produce mesh-local skin matrices for the selected skinned mesh node.
   world must contain the evaluated matrices of every node. */
int isabellBuildGltfSkinMatrices(const IsabellGltfScene* scene,uint32_t meshNode,
    const IsabellMat4* world,IsabellMat4* matrices,size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
