#pragma once

#include <VWNature/Planet/LandMaker.hpp>
#include <VWSchemas/common/Space_generated.h>
#include <VWServer/Chat/ChatRules.hpp>
#include <VWServer/Files/FileRules.hpp>
#include <VWServer/Ownership/OwnershipRules.hpp>
#include <VWServer/Servers/ServerMap.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Weather/CloudWeather.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::server {

/// The settings of one world.
struct WorldRules {
    /// Several servers may run parts of the same world. Each has another number, and all
    /// count the time from the same moment. Without one it begins with the first step.
    std::uint16_t server_number = 0;
    std::optional<TimePoint> began_at{};
    /// Nobody can be on land that another server runs.
    ServerMap servers{};
    [[nodiscard]] bool runs(const wire::WorldPosition& place) const {
        return servers.server_of(place) == server_number;
    }

    std::uint16_t tick_rate_hz = 30;
    /// Players start on the ground here, whatever height this says.
    wire::WorldPosition spawn = position_of(globe::Place::above({0.0, 0.0, 1.0}, 0.0));

    /// Where newcomers stand, when that is not the spawn: in a town, say. The spawn stays what the
    /// grid of cities begins with, so it never moves.
    std::optional<wire::WorldPosition> arrival{};
    [[nodiscard]] const wire::WorldPosition& way_in() const { return arrival ? *arrival : spawn; }

    /// For a life-size avatar. A giant is faster by its scale.
    float max_speed_mps = 60.0F;

    /// Extra distance allowed per move for network jitter.
    float move_slack_metres = 0.5F;

    /// Refuse those who fly or sink into the land.
    bool checks_height = true;

    float view_distance_metres = 256.0F;

    /// How long to wait after going somewhere far at once, and after a no.
    std::chrono::milliseconds time_between_travels{5'000};
    std::chrono::milliseconds time_between_refused_travels{500};

    /// What avatars may cost each player, in bytes of datagrams. 30 times a second
    /// this is 67 kB/s.
    std::size_t avatar_bytes_per_tick = 2 * packets::kMaxDatagramBytes;
    std::chrono::seconds idle_timeout{15};

    /// 0 means no cap beyond what the operating system allows.
    std::size_t max_players = 0;

    /// Guests are connected but have not said hello yet. When there are too many, the
    /// one who has waited longest goes.
    std::size_t max_guests = 128;
    std::chrono::seconds hello_timeout{10};

    /// What one device may hold, guests and players together. It may enter twice as often
    /// in a row, and after that once in so many seconds. 0 means no limit, for programs
    /// on one machine that all have the same address.
    std::size_t connections_per_device = 4;
    std::chrono::seconds time_per_arrival{5};

    /// What the transport must have room for. 0 means no cap.
    [[nodiscard]] std::size_t max_connections() const {
        return max_players == 0 ? 0 : max_players + max_guests;
    }

    /// The sky when the world starts. By default the one that apps without a server
    /// show at that moment.
    CloudWeather weather = CloudWeather::standard_at(
        std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count());

    /// Without a plan of a planet it is a smooth ball.
    nature::LandMaker land{};

    /// How fast each player may receive land.
    std::size_t land_bytes_per_second = 256 * 1024;

    /// How many chunks of land the server makes in one tick, so that making them
    /// cannot hold up the world.
    std::size_t new_land_per_tick = 2;

    /// Whether voices and movements go from one player to another through the server, for a
    /// network that cannot join two devices directly.
    bool passes_on_for_neighbours = true;

    /// Whether the network joins the devices of friends who are neighbours, so that voices and
    /// movements go past the server. Each then learns where the other is on the internet.
    bool joins_friends = true;

    OwnershipRules ownership{};
    ChatRules chat{};
    FileRules files{};

    /// How many people someone may ask to be friends in a row, and after that one in so long.
    std::size_t friend_requests_in_a_row = 10;
    std::chrono::milliseconds time_per_friend_request{60'000};

    /// What someone may ask of their inventory in a row, and after that one in so long.
    std::size_t inventory_requests_in_a_row = 100;
    std::chrono::milliseconds time_per_inventory_request{100};
};

}  // namespace vw::server
