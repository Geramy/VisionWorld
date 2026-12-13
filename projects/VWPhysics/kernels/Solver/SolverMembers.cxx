#include "Solver.hxx"
// Packs what the touching things bring with them.
VW_KERNEL void SolverMembers(VW_ONLY const Range* range, VW_ONLY const BodyMotion* motions,
                             VW_ONLY const BodyMass* masses, VW_ONLY Four* speeds,
                             VW_ONLY Four* ways, VW_ONLY Four* eases, VW_ONLY Four* gains) {
  const unsigned me = VW_LANE;
  if (me < range->count) {
    speeds[me * 2] = four(motions[me].speed, 0.0F);
    speeds[me * 2 + 1] = four(motions[me].spin, 0.0F);
    ways[me * 2] = four(motions[me].moved, 0.0F);
    ways[me * 2 + 1] = four(motions[me].turned, 0.0F);
    const Symmetric3 ease = masses[me].ease;
    eases[me * 2] = Four{ease.xx, ease.yy, ease.zz, ease.xy};
    eases[me * 2 + 1] = Four{ease.xz, ease.yz, masses[me].lightness, masses[me].is_free};
    gains[me * 2] = four(masses[me].speed_gain, 0.0F);
    gains[me * 2 + 1] = four(masses[me].spin_gain, 0.0F);
  }
}
