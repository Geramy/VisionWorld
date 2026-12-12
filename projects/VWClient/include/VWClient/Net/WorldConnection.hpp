#pragma once

#include <VWClient/Net/ConnectionReport.hpp>
#include <VWClientCore/Net/ServerAddress.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <thread>
#include <vector>

namespace vw::client {

/// Keeps the player connected to a server, on a thread of its own, and comes back
/// after a lost connection. The drawing thread never waits for it.
class WorldConnection {
public:
    using SharedReport = std::shared_ptr<std::atomic<ConnectionReport>>;

    /// `addresses` are tried in order; see ServerAddress::parse_list(). None means
    /// that the player is alone.
    WorldConnection(std::string_view addresses, SharedReport report);

    /// For the drawing thread. Null when there is nothing new.
    [[nodiscard]] const AvatarSnapshot* take_avatars() { return avatars_.take(); }
    /// Where the server put the player. Null when it has not since the last call.
    [[nodiscard]] const wire::Vec3* take_correction() { return corrections_.take(); }
    /// `stance` is in the world.
    void player_stands(const PlayerStance& stance) { stances_.publish(stance); }

private:
    void run(const std::stop_token& stop, const std::vector<ServerAddress>& addresses);
    /// Returns when the player leaves or the server is gone.
    void visit(const std::stop_token& stop, net::SocketTransport transport);
    void show_nobody();
    void report(ConnectionState state, std::size_t others_in_view = 0);
    static void pause(const std::stop_token& stop, std::chrono::milliseconds time);

    SharedReport report_;
    LatestValue<AvatarSnapshot> avatars_;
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
