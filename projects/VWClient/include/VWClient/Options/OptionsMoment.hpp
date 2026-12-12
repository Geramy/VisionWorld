#pragma once

#include <VWClientCore/Options/OptionBoard.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::client {

/// The options that hang in the world in one frame.
struct OptionsMoment {
    /// In the player's room.
    OptionBoard board;
    /// That of the page.
    std::uint32_t number = 0;
    /// The row that a pinch is on.
    std::optional<std::size_t> pressed;
    /// Of the land that they are for. May be null.
    LandBorders::Steps borders;
};

}  // namespace vw::client
