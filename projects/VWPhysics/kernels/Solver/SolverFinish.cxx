#include "Solver.hxx"
/// What a step leaves behind for one touch.
struct Left {
  Four pressed;
  Four strongest;
  Four apart;
  Four dragged;
};
// Adding 0 makes 0 of -0, as the engine does.
VW_KERNEL void SolverFinish(VW_ONLY const Range* range, VW_ONLY const Four* heads,
                            VW_ONLY const Four* pressed, VW_ONLY const Four* strongest,
                            VW_ONLY const Four* aparts, VW_ONLY const Four* rubbed,
                            VW_ONLY Left* left) {
  const unsigned me = VW_LANE;
  if (me < range->count) {
    const Real3 normal = three(heads[me * kHeads]), first = three(heads[me * kHeads + 2]);
    const Four rub = rubbed[me];
    left[me].pressed = pressed[me] + 0.0F;
    left[me].strongest = strongest[me] + 0.0F;
    left[me].apart = aparts[me * 2];
    left[me].dragged =
        four(more(times(first, rub.x), times(crossed(normal, first), rub.y)), rub.z) + 0.0F;
  }
}
