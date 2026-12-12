#pragma once

#include <cstdint>

namespace vw::land {

/// What a person may do on land. None of them includes another. Values are stored:
/// add new ones at the end and never renumber one.
enum class Action : std::uint8_t {
    Enter,
    Build,
    Terraform,
    MoveObjects,
    /// Copy the owner's things that stand here.
    Copy,
    /// Hand on the owner's things that stand here. Giving the land itself away
    /// always takes its owner.
    Transfer,
    /// Decide who may do what here.
    Manage,
};

}  // namespace vw::land
