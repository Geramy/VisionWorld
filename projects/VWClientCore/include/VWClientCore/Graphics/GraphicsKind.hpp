#pragma once

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// What a player can have drawn finer or plainer.
enum class GraphicsKind : std::uint8_t {
    /// The pictures on skin and clothes.
    People,
    /// What people built or brought along.
    Things,
    Ground,
    Sky,
    Water,
    /// On the ground, of things and people.
    Shadows,
    /// How far away people and land are still drawn finely.
    Distance,
    /// How many pixels the whole picture has.
    Sharpness,
};

inline constexpr std::size_t kGraphicsKinds = 8;

/// Usual is what the headset draws when nobody has chosen anything.
enum class GraphicsStep : std::uint8_t { Low, Usual, High, Highest };

}  // namespace vw::client
