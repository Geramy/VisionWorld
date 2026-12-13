#include "Solver.hxx"
VW_KERNEL void SolverBounce(VW_ONLY const Range* range, VW_ONLY const Pass* pass,
                            VW_ONLY const Words* links, VW_ONLY const Four* heads,
                            VW_ONLY const Four* points, VW_ONLY const Four* masses,
                            VW_ONLY Four* pressed, VW_ONLY const Four* strongest,
                            VW_ONLY const Four* aparts, VW_ONLY const Four* eases,
                            VW_ONLY Four* speeds) {
  const unsigned lane = VW_LANE;
  if (lane < range->count) {
    bounce_touch(pass, links, heads, points, masses, pressed, strongest, aparts, eases, speeds,
                 range->first + lane);
  }
}
