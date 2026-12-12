#pragma once

#include <cstdint>

namespace vw::land {

/// What someone may ask for about a piece of land. Values are part of the protocol: add
/// new ones at the end.
enum class LandOption : std::uint8_t {
    Claim,
    Split,
    /// Join it with another piece next to it.
    Merge,
    Give,
    /// Make it a public road, or end that when it is one.
    SetRoad,
    /// Give and take rights, close and open the land, and ban people.
    ManageRights,
    /// Give a city another name.
    Rename,
    /// Give land up for good, see LetGo.
    LetGo,
};

}  // namespace vw::land
