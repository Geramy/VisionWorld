#pragma once

#include <cstdint>

namespace vw::land {

/// Values are stored: never renumber them.
enum class RoleId : std::uint32_t {
    /// May do everything, also give away what the group owns. Others cannot remove it.
    Head = 0,
    /// What newcomers get.
    Member = 1,
};

}  // namespace vw::land
