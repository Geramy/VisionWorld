#include "Solver.hxx"
// Friction along the surface, about the normal and against rolling, then every point.
VW_KERNEL void SolverSolve(VW_ONLY const Range* range, VW_ONLY const Pass* pass,
                           VW_ONLY const Words* links, VW_ONLY const Four* heads,
                           VW_ONLY const Four* points, VW_ONLY const Four* masses,
                           VW_ONLY Four* pressed, VW_ONLY Four* rubbed, VW_ONLY Four* strongest,
                           VW_ONLY Four* rolled, VW_ONLY const Four* eases,
                           VW_ONLY const Four* ways, VW_ONLY Four* speeds) {
  const unsigned lane = VW_LANE;
  if (lane < range->count) {
    solve_touch(pass, links, heads, points, masses, pressed, rubbed, strongest, rolled, eases, ways,
                speeds, range->first + lane);
  }
}
