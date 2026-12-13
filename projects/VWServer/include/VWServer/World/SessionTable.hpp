#pragma once

#include <VWServer/World/CrowdMap.hpp>
#include <VWServer/World/PlayerSession.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace vw::server {

/// Everyone in the world, found by the peer their packets come from.
class SessionTable {
public:
    /// `server` is the number of this server, see WorldRules.
    explicit SessionTable(std::uint16_t server = 0)
        : next_player_((std::uint64_t{server} << kBitsOfCount) + 1) {}

    /// The new session, or the existing one when this peer has already joined.
    PlayerSession& join(PeerId peer, const std::string& display_name,
                        const wire::WorldPosition& spawn, TimePoint now);

    /// False when the peer had no session.
    bool leave(PeerId peer);

    [[nodiscard]] PlayerSession* find(PeerId peer);
    /// The same for someone who just said something.
    [[nodiscard]] PlayerSession* hear(PeerId peer, TimePoint now);

    /// To be called whenever a session has got another place.
    void has_moved(const PlayerSession& session) { crowd_.put(session); }
    [[nodiscard]] const CrowdMap& crowd() const { return crowd_; }

    [[nodiscard]] std::vector<PeerId> peers_silent_since(TimePoint time) const;
    [[nodiscard]] std::size_t size() const { return sessions_.size(); }

    [[nodiscard]] auto begin() const { return sessions_.begin(); }
    [[nodiscard]] auto end() const { return sessions_.end(); }

private:
    static constexpr unsigned kBitsOfCount = 48;

    std::map<PeerId, PlayerSession> sessions_;
    CrowdMap crowd_;
    /// Counts on from the number of the server, so no two servers give the same id.
    std::uint64_t next_player_;
    /// Slots given up by those who left.
    std::vector<std::size_t> free_slots_;
};

}  // namespace vw::server
