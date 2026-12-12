#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <map>
#include <span>
#include <string>

namespace vw::client {

/// Everyone else this player has been told about.
class OtherPlayers {
public:
    void joined(PlayerId player, std::string display_name);
    void left(PlayerId player);

    /// Brings everyone to `tick`. The server sends far players less often, so those
    /// it left out keep going the way they went. Drops whoever it stopped sending.
    void advance_to(std::uint32_t tick, std::uint16_t tick_rate_hz);

    /// Takes in avatars as they were at `tick`, which may be a late one. `self` is
    /// left out.
    void heard_of(std::span<const wire::AvatarState> avatars, PlayerId self, std::uint32_t tick);

    /// Empty when the player is unknown.
    [[nodiscard]] std::string name_of(PlayerId player) const;

    /// Everyone in view at the tick of the last advance_to().
    [[nodiscard]] const std::map<PlayerId, wire::AvatarState>& in_view() const { return in_view_; }

    /// How old the news of those in view is, on average.
    [[nodiscard]] double average_age_ticks() const;

private:
    struct News {
        wire::AvatarState avatar;
        std::uint32_t tick;
    };

    [[nodiscard]] std::uint32_t age_of(std::uint32_t tick) const;
    void show(PlayerId player, const News& news);

    std::uint32_t tick_ = 0;
    std::uint16_t tick_rate_hz_ = 1;
    std::map<PlayerId, std::string> names_;
    std::map<PlayerId, News> news_;
    std::map<PlayerId, wire::AvatarState> in_view_;
    /// Who left, and when. Datagrams about them may still be on their way.
    std::map<PlayerId, std::uint32_t> left_;
};

}  // namespace vw::client
