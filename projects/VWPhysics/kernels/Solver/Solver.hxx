#pragma once

// What every kernel of the solver begins with. The engine's headers come inside an unnamed
// namespace, because the translator wants functions with references to be local.
#include <loomcxx/kernel.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
namespace {
#include <VWPhysics/Solver/BodyMotion.hpp>
#include <VWPhysics/Solver/Touch.hpp>
}  // namespace
using namespace vw::physics;
#include "../Parts/Touching.hxx"

#define VW_KERNEL \
  [[loom::kernel, loom::workgroup_count(65536, 1, 1), loom::workgroup_size(64, 1, 1)]]
#define VW_ONLY [[loom::noalias]]
#define VW_LANE (loom::kernel::workgroup::id.x * 64 + loom::kernel::workitem::id.x)
