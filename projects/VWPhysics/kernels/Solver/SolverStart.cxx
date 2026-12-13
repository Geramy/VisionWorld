#include "Solver.hxx"
// Starts with what was needed in the small step before.
VW_KERNEL void SolverStart(VW_ONLY const Range* range, VW_ONLY const Words* links,
                           VW_ONLY const Four* heads, VW_ONLY const Four* points,
                           VW_ONLY const Four* pressed, VW_ONLY const Four* rubbed,
                           VW_ONLY const Four* rolled, VW_ONLY const Four* eases,
                           VW_ONLY Four* speeds) {
  const unsigned lane = VW_LANE;
  if (lane < range->count) {
    start_touch(links, heads, points, pressed, rubbed, rolled, eases, speeds, range->first + lane);
  }
}
