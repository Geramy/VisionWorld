#pragma once

#include <VWLand/People/People.hpp>
#include <VWServer/Interest/InterestGrid.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>
#include <VWShared/Packets/Movement/VWPosesPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::server {

/// Passes on how people hold their heads and hands to those near them: often to whoever
/// stands close, and never further than anybody sees a hand. Of each person only the last
/// word is kept, and only until it is old.
class PoseUpdates {
public:
    static constexpr float kViewMetres = 40.0F;
    /// For one player. 30 times a second this is 19 kB/s in a dense crowd.
    static constexpr std::size_t kMaxPerTick = 12;

    void hear(const PlayerSession& from, const avatar::TrackedBody& body, std::uint32_t tick);

    /// Calls `send(peer, packet)` for each packet of this tick, at most one for each player.
    /// People who blocked each other learn nothing.
    template <typename Send>
    void send_all(const InterestGrid& grid, std::uint32_t tick, const land::People& people, Send&& send) {
        if (tick % kForgetTicks == 0) {
            forget_old(tick);
        }
        if (!has_any(tick)) {
            return;
        }
        for (const auto& group : grid.groups()) {
            const auto around = grid.around(group.cell, packets::VWAvatarsPacket::kMaxInView + 1);
            for (const auto* viewer : group.members) {
                find_due(*viewer, around, tick);
                leave_out_blocked(*viewer, people, tick);
                if (!due_.empty()) {
                    send(viewer->peer(), packets::VWPosesPacket{tick, write_due(*viewer, tick)});
                }
            }
        }
    }

private:
    static constexpr std::uint32_t kForgetTicks = 30;

    /// In the slot of whoever holds themselves like that.
    struct Held {
        PlayerId player{};
        std::uint32_t heard = 0;
        std::uint32_t written = 0;
        avatar::TrackedBody body{};
        wire::CoarsePose pose{};
    };
    struct Due {
        /// More than 1 when they have waited too long.
        float urgency;
        const PlayerSession* from;
    };

    [[nodiscard]] bool has_any(std::uint32_t tick) const;
    /// Also what people left behind who are gone.
    void forget_old(std::uint32_t tick);
    void find_due(const PlayerSession& viewer, std::span<const PlayerSession* const> around, std::uint32_t tick);
    void leave_out_blocked(const PlayerSession& viewer, const land::People& people, std::uint32_t tick);
    [[nodiscard]] std::vector<wire::CoarsePose> write_due(const PlayerSession& viewer, std::uint32_t tick);
    [[nodiscard]] std::uint32_t& last_sent(const PlayerSession& viewer, const PlayerSession& from);

    std::vector<Held> held_;
    /// When anybody was heard.
    std::uint32_t last_heard_ = 0;
    bool has_heard_ = false;
    /// By the slots of the viewer and of the other. 0 means never.
    std::vector<std::vector<std::uint32_t>> last_sent_;
    std::vector<Due> due_;
};

}  // namespace vw::server
