# glTF scenes and animation

Load geometry with `isabellLoadGltf` and scene metadata with
`isabellLoadGltfScene` from `isabell/isabell_gltf_scene.h`. Both accept a
file path. Destroy each result with its corresponding destroy function.
The scene loader owns its arrays until `isabellDestroyGltfScene`.

Allocate `scene.nodeCount` poses and world matrices. Call
`isabellEvaluateGltfScene(&scene, clipIndex, seconds, loop, poses, world,
scene.nodeCount)` each frame. Use clip index -1 for the rest pose. World
matrices use glTF node indices. Nodes with explicit matrices retain those
matrices. The loader orders parents before children for evaluation.

For a node with a skin, allocate `scene.skins[scene.nodes[node].skin].jointCount`
matrices and call `isabellBuildGltfSkinMatrices` with the evaluated world
matrices. The result transforms vertices in mesh-local space. Upload it to
the skinning shader and apply the mesh node world transform when drawing.
The mesh node's mesh index maps to the first flattened geometry primitive
through `scene.meshFirstPrimitive`.

The geometry importer exposes JOINTS_0 and WEIGHTS_0 as four indices and
weights when available. Additional joint sets and texture transforms are not
imported. The caller selects which nodes to draw and manages GPU buffers.

## Morph targets

Each primitive contains optional position, normal and tangent deltas in
`morphTargets`. Allocate a weight array with the node's `morphWeightCount`
and call `isabellEvaluateGltfMorphWeights` with the same clip, time and looping
settings used for the scene pose. It uses node weights, then mesh defaults,
then zero when no defaults exist. STEP, LINEAR and CUBICSPLINE are supported.

Call `isabellApplyGltfMorphs` to write positions and normalized normals to a
separate vertex array before skinning. Tangent deltas are available for
applications that maintain their own tangent buffers. Weights are not clamped.

## Compressed geometry

EXT_meshopt_compression is decoded by the bundled meshoptimizer 0.22 decoder.
Attribute, triangle and index modes and the octahedral, quaternion and
exponential filters are supported. KHR_draco_mesh_compression requires Draco
headers and a library at build time. CMake enables it when found. Set
`ISABELL_ENABLE_DRACO=OFF` to disable it, or provide
`ISABELL_DRACO_INCLUDE_DIR`, `ISABELL_DRACO_CONFIG_DIR` and
`ISABELL_DRACO_LIBRARY` explicitly. Draco assets fail to load when support is
disabled. The importer supports triangle meshes and the first UV and skin
attribute sets.

The bundled meshoptimizer license is in
`third_party/meshoptimizer/LICENSE.md`.
Return values must be checked before using outputs.

The self-contained `tests/animated.gltf` fixture covers hierarchy, skinning
and animation interpolation in the `isabell_gltf_scene` CTest.
Additional CTests exercise morph animation, meshopt and, when enabled, Draco.


## Runtime integration

Create an `IsabellGltfPlayer` with `isabellCreateGltfPlayer(&scene)`. The
scene must outlive the player. Each player owns its buffers, so multiple
instances can play the same scene independently.

1. Call `isabellPlayGltfClip` with a clip index, speed, loop flag and fade
   duration in seconds. Clip -1 selects the rest pose. Negative speed plays
   backwards. A second fade during an active fade is rejected. An immediate
   play cancels the active fade.
2. Call `isabellUpdateGltfPlayer` with the elapsed seconds. Use zero to
   refresh immediately after a play call. The player blends local poses and
   morph weights during fades, then rebuilds world matrices.
3. Use `isabellGltfNodePrimitiveRange` to locate a node's primitives in the
   matching imported asset. Read the world matrices and per-node weights with
   `isabellGltfPlayerWorld` and `isabellGltfPlayerMorphWeights`.
4. Apply morphs with `isabellApplyGltfMorphs`. For skinned nodes, build
   mesh-local joint matrices with `isabellBuildGltfSkinMatrices` using the
   player's world matrices. Upload the resulting data to the renderer.
5. If needed, call `isabellGltfWorldBounds` with the morphed vertices and
   optional skin matrices to calculate a world-space AABB.

Check return values before using outputs. The player owns its returned arrays
until destruction. Bounds are calculated on the CPU over all vertices and are
intended for tools or occasional updates. For large animated crowds, use
precomputed conservative bounds or a renderer-specific GPU path.

The helpers do not upload buffers or schedule GPU work. Destroy the player with
`isabellDestroyGltfPlayer` before destroying its scene. The runtime CTest
covers playback, crossfades, morph application, primitive ranges and bounds.
