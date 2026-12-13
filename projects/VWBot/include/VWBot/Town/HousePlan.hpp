#pragma once

#include <VWBot/Town/Finish.hpp>

#include <cstdint>

namespace vw::bot {

/// How one house of the town looks. Metres.
struct HousePlan {
    enum class Use : std::uint8_t { Home, Shop, Cafe };

    /// Width of the front, and depth.
    float wide = 8.0F;
    float deep = 7.0F;
    bool has_upper_floor = false;
    /// The door is on the right then, and the open window on the left.
    bool is_mirrored = false;
    Use use = Use::Home;
    std::uint32_t walls = 0xE8'D9'BC;
    std::uint32_t roof = 0xA8'4F'36;
    /// Of the door and the shutters.
    std::uint32_t paint = 0x3F'6E'7A;

    static constexpr float kWall = 0.25F;
    /// From floor to ceiling.
    static constexpr float kRoom = 2.7F;
    /// From one floor to the next.
    static constexpr float kStorey = 2.95F;

    [[nodiscard]] float wall_height() const { return has_upper_floor ? kStorey + kRoom : kRoom; }
    [[nodiscard]] float roof_height() const { return deep * 0.36F; }
    /// -1 for the left half of the front, 1 for the right.
    [[nodiscard]] float door_side() const { return is_mirrored ? 1.0F : -1.0F; }
    [[nodiscard]] float door_x() const { return door_side() * wide * 0.24F; }
    [[nodiscard]] float window_x() const { return -door_side() * wide * 0.2F; }
};

}  // namespace vw::bot
