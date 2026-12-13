#pragma once

// All passes of a step for a few whole groups of touching things in one workgroup of VW_WIDTH
// lanes. `ranges` are touches that can be solved at the same time. Nothing in it touches what another workgroup has.
#include "Solver.hxx"

struct Island {
  unsigned first_member;
  unsigned members;
  unsigned first_phase;
  unsigned phases;
};

#define VW_WAIT()                                                                   \
  loom::kernel::barrier<loom::memory_space::global, loom::atomic::scope::workgroup, \
                        loom::atomic::ordering::acq_rel>()
#define VW_EACH_TOUCH(WORK)                                       \
  for (unsigned p = 0; p < phases; ++p) {                         \
    const unsigned first = ranges[first_phase + p].first;          \
    const unsigned last = first + ranges[first_phase + p].count;   \
    for (unsigned me = first + lane; me < last; me += VW_WIDTH) { \
      WORK;                                                       \
    }                                                             \
    VW_WAIT();                                                    \
  }
#define VW_EACH_MEMBER(WORK)                                               \
  for (unsigned i = first_member + lane; i < last_member; i += VW_WIDTH) { \
    WORK;                                                                  \
  }                                                                        \
  VW_WAIT();

[[loom::kernel, loom::workgroup_count(65536, 1, 1), loom::workgroup_size(VW_WIDTH, 1, 1)]]
void VW_NAME(VW_ONLY const Island* islands, VW_ONLY const Range* ranges, VW_ONLY const Pass* pass,
             VW_ONLY const Words* links, VW_ONLY const Four* heads, VW_ONLY const Four* points,
             VW_ONLY const Four* masses, VW_ONLY Four* pressed, VW_ONLY Four* rubbed,
             VW_ONLY Four* strongest, VW_ONLY Four* rolled, VW_ONLY const Four* aparts,
             VW_ONLY const Four* eases, VW_ONLY const Four* gains, VW_ONLY Four* ways,
             VW_ONLY Four* speeds) {
  const unsigned group = loom::kernel::workgroup::id.x, lane = loom::kernel::workitem::id.x;
  const unsigned first_phase = islands[group].first_phase, phases = islands[group].phases;
  const unsigned first_member = islands[group].first_member;
  const unsigned last_member = first_member + islands[group].members;
  const float seconds = pass->seconds;
  const unsigned parts = pass->parts;
  for (unsigned part = 0; part < parts; ++part) {
    VW_EACH_MEMBER(speeds[i * 2] = speeds[i * 2] + gains[i * 2] * seconds;
                   speeds[i * 2 + 1] = speeds[i * 2 + 1] + gains[i * 2 + 1] * seconds)
    VW_EACH_TOUCH(start_touch(links, heads, points, pressed, rubbed, rolled, eases, speeds, me))
    VW_EACH_TOUCH(solve_touch(pass, links, heads, points, masses, pressed, rubbed, strongest,
                              rolled, eases, ways, speeds, me))
    VW_EACH_MEMBER(ways[i * 2] = ways[i * 2] + speeds[i * 2] * seconds;
                   ways[i * 2 + 1] = ways[i * 2 + 1] + speeds[i * 2 + 1] * seconds)
    VW_EACH_TOUCH(solve_touch(pass + 1, links, heads, points, masses, pressed, rubbed, strongest,
                              rolled, eases, ways, speeds, me))
  }
  VW_EACH_TOUCH(bounce_touch(pass, links, heads, points, masses, pressed, strongest, aparts, eases,
                             speeds, me))
}
