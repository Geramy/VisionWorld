#include "Solver.hxx"
VW_KERNEL void SolverGain(VW_ONLY const Range* range, VW_ONLY const Pass* pass,
                          VW_ONLY const Four* gains, VW_ONLY Four* speeds) {
  const unsigned me = VW_LANE;
  if (me != 0 && me < range->count) {
    const float seconds = pass->seconds;
    speeds[me * 2] = speeds[me * 2] + gains[me * 2] * seconds;
    speeds[me * 2 + 1] = speeds[me * 2 + 1] + gains[me * 2 + 1] * seconds;
  }
}
