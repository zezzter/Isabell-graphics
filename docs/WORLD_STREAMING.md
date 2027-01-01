# World streaming helpers

Include `isabell/isabell_world_stream.h` and link Isabell. The helpers operate
on caller-owned CPU arrays. Upload results and synchronize GPU use separately.

## Terrain skirts

Build a regular grid with `isabellBuildTerrainGrid`. Reserve an additional
4*cells vertices and 24*cells indices for `isabellBuildTerrainSkirt`.
The function appends lowered perimeter vertices and writes skirt indices to
a separate index array. Draw these with the combined vertex buffer. Choose a
positive depth large enough to hide neighboring LOD gaps. Skirts conceal gaps
and can be visible from below.

## Mesh LOD

Keep the previous level per object and call `isabellSelectMeshLod` with
increasing distance thresholds and a hysteresis fraction such as 0.1.
Level zero is the highest detail. Invalid thresholds retain the current level.

## Animation

`isabellSampleJointAnimation` accepts strictly increasing key times and
frame-major joint poses. It interpolates translation and scale linearly and
uses normalized shortest-path quaternion interpolation. Looping wraps at the
last key. Supply at least one key and enough output space for all joints.
Build world matrices with `isabellBuildJointMatrices`, then apply inverse
bind matrices before GPU skinning. This helper does not import animation tracks.

## Decals

`isabellDecalOpacity` projects a position into the unit decal box and returns
a smooth boundary fade. Multiply it by the decal texture alpha. A zero fade
fraction produces a hard edge.

## Virtual texture feedback

Read back requested page coordinates and call `isabellUniqueVirtualFeedback`
to sort and deduplicate them. Output capacity must cover the original count.
Feed the unique pages into `isabellRequestVirtualPage`. The caller manages
IO, atlas uploads, page-table changes and GPU synchronization.

The CPU test `isabell_world_stream` covers capacities, LOD transitions,
keyframe wrapping, decal fading and duplicate feedback.
