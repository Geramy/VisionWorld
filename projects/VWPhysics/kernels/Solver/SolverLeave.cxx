#include "Solver.hxx"
// How the members move after the step. Adding 0 makes 0 of -0, as the engine does.
VW_KERNEL void SolverLeave(VW_ONLY const Range* range, VW_ONLY const Four* speeds,
                           VW_ONLY const Four* ways, VW_ONLY Four* moved) {
  const unsigned me = VW_LANE;
  if (me < range->count) {
    moved[me * 4] = speeds[me * 2] + 0.0F;
    moved[me * 4 + 1] = speeds[me * 2 + 1] + 0.0F;
    moved[me * 4 + 2] = ways[me * 2] + 0.0F;
    moved[me * 4 + 3] = ways[me * 2 + 1] + 0.0F;
  }
}
