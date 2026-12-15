#pragma once

#include <VWLand/People/People.hpp>
#include <VWServer/Interest/InterestGrid.hpp>
#include <VWServer/Interest/Turns.hpp>
#include <VWServer/World/PlayerSession.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Packets/Movement/VWPosesPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::server {

/// Passes on how people hold their heads and hands to those near them: often to whoever
/// stands close, and never further than anybody sees a hand. Of each person only the last
/// word is kept, and only until it is old. Whoever says nothing costs nothing: they get into
/// the rows of those around with their first word and out of them when it is old.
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
            new_speakers_.clear();
            return;
        }
        for (const auto& group : grid.groups()) {
            bring_in(grid, group);
            for (const auto* viewer : group.members) {
                if (viewer->is_companion()) {
                    continue;
                }
                auto poses = choose(grid, *viewer, people, tick);
                if (!poses.empty()) {
                    send(viewer->peer(), packets::VWPosesPacket{tick, std::move(poses)});
                }
            }
        }
        new_speakers_.clear();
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
    static constexpr std::size_t kPaces = 3;
    /// Whom one player hears.
    struct Listener {
        PlayerId player{};
        Turns<kPaces> turns{{}};
    };

    [[nodiscard]] bool has_any(std::uint32_t tick) const;
    /// Also what people left behind who are gone.
    void forget_old(std::uint32_t tick);
    /// Puts whoever came near, or said their first word, into the rows of the group.
    void bring_in(const InterestGrid& grid, const InterestGrid::Group& group);
    [[nodiscard]] std::vector<wire::CoarsePose> choose(const InterestGrid& grid, const PlayerSession& viewer,
                                                       const land::People& people, std::uint32_t tick);
    /// The same for everybody who gets it now.
    [[nodiscard]] const wire::CoarsePose& written(Held& held, std::uint32_t tick);
    [[nodiscard]] bool holds(const PlayerSession& session) const {
        return session.slot() < held_.size() && held_[session.slot()].player == session.player();
    }

    std::vector<Held> held_;
    /// When anybody was heard.
    std::uint32_t last_heard_ = 0;
    bool has_heard_ = false;
    /// Who was not heard for so long that nobody waited for them any more, and now was.
    std::vector<std::pair<std::size_t, PlayerId>> new_speakers_;
    /// By slot.
    std::vector<Listener> listeners_;
};

}  // namespace vw::server
