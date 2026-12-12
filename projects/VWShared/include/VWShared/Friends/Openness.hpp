#pragma once

#include <cstdint>

namespace vw::land {

/// What a friend may know about where someone is. Each step includes those before it.
/// Values are stored and part of the protocol: never reuse or renumber one.
enum class Openness : std::uint8_t {
    Nothing = 0,
    /// The city they are in.
    City = 1,
    /// Also may come to them at once, from anywhere.
    Visits = 2,
};

[[nodiscard]] constexpr bool is_openness(std::uint8_t number) { return number <= 2; }

}  // namespace vw::land
