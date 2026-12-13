#pragma once

#include <VWShared/Core/SpaceCell.hpp>

namespace vw::server {

/// Players are sorted into these to find who can see whom.
using InterestCell = SpaceCell<32>;

}  // namespace vw::server
