#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::things {

inline constexpr std::size_t kMaxPartNameBytes = 128;
inline constexpr std::size_t kMaxActiveAnims = 16;
inline constexpr std::size_t kMaxPartOverrides = 64;
inline constexpr std::size_t kMaxMenuOptions = 16;
inline constexpr std::size_t kMaxSeats = 16;
inline constexpr std::size_t kMaxPartControls = 16;

/// A player click, menu action, stand request, or live physical hand-control input on an object.
struct ThingClick {
    ThingId thing{};
    /// 1-based named part ID from the model's vertex groups (0 = whole object / unnamed).
    std::uint32_t part_id = 0;
    std::string part_name{};
    /// Empty = regular click; "menu:<id>" = menu action; "stand" = leave seat;
    /// "control" / "control_end" = physical hand control deflection.
    std::string action{};
    float value_x = 0.0F;
    float value_y = 0.0F;

    [[nodiscard]] bool operator==(const ThingClick&) const = default;
};

/// One script-defined button shown when a player quickly taps/clicks an object.
struct ThingMenuOption {
    std::string id{};
    std::string label{};
    std::string symbol{};

    [[nodiscard]] bool operator==(const ThingMenuOption&) const = default;
};

/// One script-defined chair/seat in the object's local frame (metres from object center + yaw).
struct ThingSeat {
    std::string id{};
    float ox = 0.0F;
    float oy = 0.0F;
    float oz = 0.0F;
    float yaw_deg = 0.0F;
    /// Occupying PlayerId (0 when free).
    PlayerId occupant{};

    [[nodiscard]] bool operator==(const ThingSeat&) const = default;
};

/// Physical hand-grabbable control mode for a named mesh part (joystick, lever, or dial).
enum class PartControlMode : std::uint8_t {
    Joystick = 0,
    Lever = 1,
    Dial = 2,
};

/// Script-defined physical hand control attached to a named mesh part (e.g., CyclicStick).
struct PartControl {
    std::uint32_t part_id = 0;
    PartControlMode mode = PartControlMode::Joystick;
    float min_x = -25.0F;
    float max_x = 25.0F;
    float min_y = -25.0F;
    float max_y = 25.0F;
    float reach = 0.38F;

    [[nodiscard]] bool operator==(const PartControl&) const = default;
};

/// One currently playing attached animation clip on a placed object.
struct ActiveAnim {
    std::string name{};
    /// Server clock seconds when this clip started playing.
    float started_at = 0.0F;
    float speed = 1.0F;
    bool loop = false;

    [[nodiscard]] bool operator==(const ActiveAnim&) const = default;
};

/// Script-driven procedural transform override for a single named part (metres + Euler degrees).
struct PartOverride {
    std::uint32_t part_id = 0;
    float px = 0.0F;
    float py = 0.0F;
    float pz = 0.0F;
    float rx = 0.0F;
    float ry = 0.0F;
    float rz = 0.0F;

    [[nodiscard]] bool operator==(const PartOverride&) const = default;
};

/// Authoritative animation, interaction menu, seating, and hand-control state for one object.
struct ThingAnimState {
    ThingId thing{};
    /// Bitmask of 1-based part IDs whose collision is currently disabled (e.g., open door).
    std::uint64_t disabled_parts_mask = 0;
    /// Server clock seconds at the time this snapshot was sent.
    float server_time = 0.0F;
    std::vector<ActiveAnim> animations{};
    std::vector<PartOverride> overrides{};
    std::vector<ThingMenuOption> menu_options{};
    std::vector<ThingSeat> seats{};
    std::vector<PartControl> controls{};

    [[nodiscard]] bool operator==(const ThingAnimState&) const = default;
};

}  // namespace vw::things
