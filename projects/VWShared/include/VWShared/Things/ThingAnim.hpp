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

/// A player click/interaction targeting a placed object and optionally a specific named mesh part.
struct ThingClick {
    ThingId thing{};
    /// 1-based named part ID from the model's vertex groups (0 = whole object / unnamed).
    std::uint32_t part_id = 0;
    std::string part_name{};

    [[nodiscard]] bool operator==(const ThingClick&) const = default;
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

/// Authoritative animation & part-solidity state for one placed object.
struct ThingAnimState {
    ThingId thing{};
    /// Bitmask of 1-based part IDs whose collision is currently disabled (e.g., open door).
    std::uint64_t disabled_parts_mask = 0;
    /// Server clock seconds at the time this snapshot was sent.
    float server_time = 0.0F;
    std::vector<ActiveAnim> animations{};
    std::vector<PartOverride> overrides{};

    [[nodiscard]] bool operator==(const ThingAnimState&) const = default;
};

}  // namespace vw::things
