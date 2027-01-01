# Frame planning

Include `isabell/isabell_frame_plan.h` and link Isabell. These helpers
operate on CPU data and do not submit GPU work.

- Feed CPU and GPU milliseconds to `isabellUpdateFrameTiming`. Initialize
  the timing structure to zero. Smaller alpha smooths more aggressively.
- Call `isabellAdjustResolution` at a controlled interval using smoothed
  GPU time. Set a target, deadband, scale bounds and step. Use
  `isabellRenderExtent` from `isabell_util.h` for aligned dimensions. Recreate
  history and dependent targets when the extent changes.
- Initialize `IsabellMemoryBudget` with a limit and zero usage. Reserve
  logical bytes before allocation and release them after GPU completion.
  Track driver allocations separately.
- `isabellSortDrawItems` uses caller-provided scratch storage and stable
  merge sorting. It groups by pipeline and material, then depth. Transparent
  objects requiring global back-to-front order should be sorted separately.
- `isabellPlanUploadRanges` computes aligned offsets and total bytes before
  allocating a staging region. Use the device's required alignment. It does
  not issue copies or manage resource lifetimes.

The CPU test `isabell_frame_plan` covers timing, scale bounds, extents,
budget limits, sort stability and upload overflow. Measure actual frame
latency and memory on target hardware before claiming a performance gain.
