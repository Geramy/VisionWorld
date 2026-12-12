#pragma once

#include <VWClient/App/ServerSetting.hpp>
#include <VWClient/Net/AppDoor.hpp>
#include <VWClient/Net/ConnectionReport.hpp>
#include <VWClientCore/Land/LandSnapshot.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWShared/Weather/CloudWeather.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <thread>

namespace vw::client {

/// Keeps the player connected to a server, on a thread of its own, and comes back
/// after a lost connection. The drawing thread never waits for it.
class WorldConnection {
public:
    using SharedReport = std::shared_ptr<std::atomic<ConnectionReport>>;

    /// Others see `display_name`; see DisplayName.
    WorldConnection(const ServerSetting::Door& door, std::string display_name,
                    SharedReport report);

    /// For the drawing thread. Null when there is nothing new.
    [[nodiscard]] const AvatarSnapshot* take_avatars() { return avatars_.take(); }
    /// All land that has arrived. Null when nothing came or went since the last call.
    /// For one thread, which need not be the drawing thread.
    [[nodiscard]] const LandSnapshot* take_land() { return lands_.take(); }
    /// What the large map shows. Empty when it closed.
    void show_map(const std::optional<MapView>& view) { map_views_.publish(view); }
    /// The far land that has arrived for it. Null when nothing came since the last call.
    [[nodiscard]] const LandSurvey::Tiles* take_overview() { return overviews_.take(); }
    /// The server's sky at about this moment. Null when it has not been heard of since
    /// the last call.
    [[nodiscard]] const CloudWeather* take_weather() { return weathers_.take(); }
    /// Where the server put the player. Null when it has not since the last call.
    [[nodiscard]] const wire::Vec3* take_correction() { return corrections_.take(); }
    /// `stance` is in the world.
    void player_stands(const PlayerStance& stance) { stances_.publish(stance); }

private:
    void run(const std::stop_token& stop, AppDoor& door);
    /// Returns when the player leaves or the server is gone.
    void visit(const std::stop_token& stop, AppDoor::Transport transport);
    void show_nobody();
    void report(ConnectionState state, std::size_t others_in_view = 0);
    static void pause(const std::stop_token& stop, std::chrono::milliseconds time);

    std::string display_name_;
    SharedReport report_;
    LatestValue<AvatarSnapshot> avatars_;
    LatestValue<LandSnapshot> lands_;
    LatestValue<std::optional<MapView>> map_views_;
    LatestValue<LandSurvey::Tiles> overviews_;
    LatestValue<CloudWeather> weathers_;
    LatestValue<wire::Vec3> corrections_;
    LatestValue<PlayerStance> stances_;
    /// Only the network thread uses these.
    std::optional<PlayerStance> stance_;
    std::uint32_t visit_number_ = 0;
    std::optional<ConnectionState> logged_state_;

    /// Last, so it stops before the rest goes away.
    std::jthread thread_;
};

}  // namespace vw::client
