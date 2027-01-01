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
weights when available. Morph animation tracks are counted and skipped.
Additional joint sets and compressed geometry extensions are not decoded by
this API. The caller selects which nodes to draw and manages GPU buffers.
Return values must be checked before using outputs.

The self-contained `tests/animated.gltf` fixture covers hierarchy, skinning
and animation interpolation in the `isabell_gltf_scene` CTest.
