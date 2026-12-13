#pragma once

#include <VWClient/Performance/RouteStop.hpp>

#include <array>
#include <cstddef>

namespace vw::frame_times {

/// One load, drawn the same way each time. Do not change them: add new ones, or numbers from
/// before lose their meaning.
struct HeavyScene {
    enum class Built {
        Nothing,
        Town,
        /// With imported things, and painted skins on the people.
        TownOfImports,
        /// The one that bot::TownBuilder builds, with streets and houses.
        SmallTown,
    };

    const char* name;
    Built built = Built::Town;
    std::size_t people = 0;
    /// The player walks so fast through the middle of the town, in a straight line.
    float metres_per_second = 0.0F;
    float degrees_per_second = 0.0F;

    /// What is seen after so many seconds.
    [[nodiscard]] client::RouteStop at(float seconds) const {
        // Walking begins as far before the middle as it ends behind it.
        const auto ahead = metres_per_second * (seconds - kSeconds / 2.0F);
        return {.name = name,
                .x = 0.0F,
                .z = ahead,
                .yaw = 180.0F + degrees_per_second * seconds,
                .pitch = -8.0F,
                .people = people,
                .is_walking = metres_per_second > 0.0F,
                .land = client::RouteStop::Land::ServerAndFar,
                .is_built_up = built != Built::Nothing};
    }

    static constexpr float kSeconds = 2.0F;
};

inline constexpr std::array kHeavyScenes{
    HeavyScene{.name = "open land", .built = HeavyScene::Built::Nothing},
    HeavyScene{.name = "town"},
    HeavyScene{.name = "town walking", .metres_per_second = 6.0F},
    HeavyScene{.name = "town turning", .degrees_per_second = 180.0F},
    HeavyScene{.name = "open land 100 people", .built = HeavyScene::Built::Nothing, .people = 100},
    HeavyScene{.name = "town 100 people", .people = 100},
    HeavyScene{.name = "town imports 100 people", .built = HeavyScene::Built::TownOfImports, .people = 100},
    HeavyScene{.name = "town imports walking", .built = HeavyScene::Built::TownOfImports, .people = 100, .metres_per_second = 6.0F},
    HeavyScene{.name = "open land 20 people", .built = HeavyScene::Built::Nothing, .people = 20},
    HeavyScene{.name = "small town", .built = HeavyScene::Built::SmallTown},
    HeavyScene{.name = "small town walking", .built = HeavyScene::Built::SmallTown, .metres_per_second = 6.0F},
    HeavyScene{.name = "small town turning", .built = HeavyScene::Built::SmallTown, .degrees_per_second = 180.0F},
    HeavyScene{.name = "small town 20 people", .built = HeavyScene::Built::SmallTown, .people = 20},
};

}  // namespace vw::frame_times
