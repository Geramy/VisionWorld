#include "Solver.hxx"
VW_KERNEL void SolverMove(VW_ONLY const Range* range, VW_ONLY const Pass* pass,
                          VW_ONLY const Four* speeds, VW_ONLY Four* ways) {
  const unsigned me = VW_LANE;
  if (me != 0 && me < range->count) {
    const float seconds = pass->seconds;
    ways[me * 2] = ways[me * 2] + speeds[me * 2] * seconds;
    ways[me * 2 + 1] = ways[me * 2 + 1] + speeds[me * 2 + 1] * seconds;
  }
}
