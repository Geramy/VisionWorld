#pragma once

#include <VWShared/Core/Ids.hpp>

#include <variant>

namespace vw::land {

using LandOwner = std::variant<PersonId, GroupId>;

}  // namespace vw::land
