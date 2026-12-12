#pragma once

#include <cstdint>

namespace vw::client {

/// The parts of a frame that can be left out, to see what each of them costs.
enum class FramePart : std::uint8_t {
    Land,
    /// The pictures on the land. Without them it is drawn with one even colour.
    GroundPictures,
    People,
    Sky,
    /// Also in the sea, and their shade on the land.
    Clouds,
    Water,
    DarkEdges,
    /// The map, messages and everything else that is fixed in the view.
    Hud,
};

/// A choice of them.
class FrameParts {
public:
    static constexpr FrameParts all() { return FrameParts{0xFF}; }
    static constexpr FrameParts none() { return FrameParts{0}; }
    static constexpr FrameParts only(FramePart part) { return FrameParts{bit(part)}; }

    [[nodiscard]] constexpr FrameParts with(FramePart part) const {
        return FrameParts{static_cast<std::uint8_t>(bits_ | bit(part))};
    }
    [[nodiscard]] constexpr FrameParts without(FramePart part) const {
        return FrameParts{static_cast<std::uint8_t>(bits_ & ~bit(part))};
    }
    [[nodiscard]] constexpr bool has(FramePart part) const { return (bits_ & bit(part)) != 0; }

private:
    explicit constexpr FrameParts(std::uint8_t bits) : bits_(bits) {}
    static constexpr std::uint8_t bit(FramePart part) {
        return static_cast<std::uint8_t>(1U << static_cast<std::uint8_t>(part));
    }

    std::uint8_t bits_;
};

}  // namespace vw::client
