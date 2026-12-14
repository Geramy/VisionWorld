#pragma once

#include <VWServer/Interest/AvatarSchedule.hpp>
#include <VWServer/Interest/InterestGrid.hpp>
#include <VWServer/Interest/Stillness.hpp>
#include <VWServer/World/WorldRules.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::server {

/// Tells every player about the avatars around them, within the byte budget.
class AvatarUpdates {
public:
    explicit AvatarUpdates(const WorldRules& rules)
        : view_distance_(rules.view_distance_metres),
          avatars_per_tick_(avatars_within(rules.avatar_bytes_per_tick)),
          grid_(rules.view_distance_metres) {}

    /// Calls `send(peer, packet)` for each packet of this tick.
    template <typename Send>
    void send_all(const SessionTable& sessions, std::uint32_t tick, Send&& send) {
        using packets::VWAvatarsPacket;
        grid_.rebuild(sessions);
        starters_.clear();
        sessions.each_avatar([&](const PlayerSession& session) {
            stillness_.look_at(session, tick);
            if (stillness_.starts(session.slot())) {
                starters_.push_back(&session);
            }
        });
        for (const auto& group : grid_.groups()) {
            renew(group, tick);
            for (const auto* viewer : group.members) {
                if (viewer->is_companion()) {
                    continue;
                }
                const auto chosen = schedules_[viewer->slot()].choose(*viewer, grid_, stillness_, tick,
                                                                    avatars_per_tick_);
                for (auto from = chosen.begin(); from != chosen.end();) {
                    const auto count = std::min<std::ptrdiff_t>(chosen.end() - from,
                                                                VWAvatarsPacket::kMaxAvatars);
                    send(viewer->peer(), VWAvatarsPacket{tick, {from, from + count}});
                    from += count;
                }
            }
        }
    }

    /// Holds the sessions of the last send_all().
    [[nodiscard]] const InterestGrid& grid() const { return grid_; }

    /// How many avatars fit in datagrams of `bytes` together. At least 1, because
    /// players must always hear about themselves.
    [[nodiscard]] static std::size_t avatars_within(std::size_t bytes);

private:
    /// With more people around than one may see, who the nearest are is found out again after
    /// so many ticks, in which nobody gets far.
    static constexpr std::uint32_t kTicksBetweenLooks = 10;

    /// Takes in who has come, for everybody in the group.
    void renew(const InterestGrid::Group& group, std::uint32_t tick);

    float view_distance_;
    std::size_t avatars_per_tick_;
    InterestGrid grid_;
    Stillness stillness_;
    /// Who stood still until this tick.
    std::vector<const PlayerSession*> starters_;
    /// By the slot of the viewer.
    std::vector<AvatarSchedule> schedules_;
};

}  // namespace vw::server
