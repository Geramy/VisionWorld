#pragma once

#include <cstdint>

namespace vw::client {

/// The parts of a frame that can be left out, to see what each of them costs.
enum class FramePart : std::uint16_t {
    Land,
    /// The pictures on the land. Without them it is drawn with one even colour.
    GroundPictures,
    People,
    Sky,
    /// Also in the sea, and their shade on the land.
    Clouds,
    Water,
    DarkEdges,
    Names,
    /// The map, messages and everything else that is fixed in the view.
    Hud,
    /// What only those see who stand close. Left out while time is short; see SpareTime.
    FineDetails,
    /// What people built.
    Things,
    /// Goes with Land, and can only be painted apart from it.
    FarLand,
    /// Reads the look of the server's land from pictures instead of working it out in each pixel.
    KeptGround,
    /// Draws land that can have no bare rock with a smaller shader. It looks the same; see LandPass.
    SoftLand,
};

/// A choice of them.
class FrameParts {
public:
    static constexpr FrameParts all() { return FrameParts{0xFFFF}; }
    static constexpr FrameParts none() { return FrameParts{0}; }
    static constexpr FrameParts only(FramePart part) { return FrameParts{bit(part)}; }

    [[nodiscard]] constexpr FrameParts with(FramePart part) const {
        return FrameParts{static_cast<std::uint16_t>(bits_ | bit(part))};
    }
    [[nodiscard]] constexpr FrameParts without(FramePart part) const {
        return FrameParts{static_cast<std::uint16_t>(bits_ & ~bit(part))};
    }
    [[nodiscard]] constexpr bool has(FramePart part) const { return (bits_ & bit(part)) != 0; }

private:
    explicit constexpr FrameParts(std::uint16_t bits) : bits_(bits) {}
    static constexpr std::uint16_t bit(FramePart part) {
        return static_cast<std::uint16_t>(1U << static_cast<std::uint16_t>(part));
    }

    std::uint16_t bits_;
};

}  // namespace vw::client
