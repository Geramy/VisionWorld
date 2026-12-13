#pragma once

#include <VWScanCore/Model/ModelLevel.hpp>

#include <span>

namespace vw::scan {

/// Gives all levels their real size, stands them upright and puts the middle of the bottom of
/// the first one at the origin. `up` has length 1.
void place_model(std::span<ModelLevel> levels, float metres_per_unit, const avatar::Vector3& up);

}  // namespace vw::scan
