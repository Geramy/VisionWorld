#pragma once

#include <VWClientCore/Waypoints/Waypoint.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::client {

/// What is painted on the sign of a waypoint.
struct WaypointWords {
    enum class Arrow : std::uint8_t { None, Left, Right, Up, Down };

    struct Place {
        [[nodiscard]] bool operator==(const Place&) const = default;

        WaypointKind kind{};
        /// In English, or chosen by someone.
        std::string name{};
        /// It lies somewhere in this city. Empty for one that is known exactly.
        std::string city{};
        float metres = 0.0F;
    };
    /// More names than this nobody reads in passing.
    static constexpr std::size_t kMostPlaces = 8;

    [[nodiscard]] static Place place(const Waypoint& waypoint, float metres);
    /// Nobody needs to know the last metre, and each change is painted anew.
    [[nodiscard]] static float rounded(float metres);

    [[nodiscard]] bool operator==(const WaypointWords&) const = default;

    /// The first one only, unless the player turns to the sign.
    std::vector<Place> places{};
    /// How many more it stands for.
    std::size_t others = 0;
    Arrow arrow = Arrow::None;
};

}  // namespace vw::client
