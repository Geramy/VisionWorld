#pragma once

#include <VWClientCore/World/HeldPose.hpp>
#include <VWClientCore/World/Sighting.hpp>
#include <VWSchemas/movement/Avatars_generated.h>
#include <VWSchemas/movement/Poses_generated.h>
#include <VWShared/Core/CompanionRole.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Everyone else this player has been told about.
class OtherPlayers {
public:
    void joined(PlayerId player, std::string display_name, CompanionRole companion = CompanionRole::None);
    [[nodiscard]] CompanionRole companion_of(PlayerId player) const;
    void left(PlayerId player);

    /// Brings everyone to `tick`. The server sends far players less often, so those
    /// it left out keep going the way they went. Drops whoever it stopped sending.
    void advance_to(std::uint32_t tick, std::uint16_t tick_rate_hz);

    /// Takes in avatars as they were at `tick`, which may be a late one. `self` is
    /// left out.
    void heard_of(std::span<const wire::AvatarState> avatars, PlayerId self, std::uint32_t tick);

    /// Takes in how some of them held themselves, as a packet of `tick` says. `self` is left out.
    void heard_poses(std::span<const wire::CoarsePose> poses, PlayerId self, std::uint32_t tick);

    /// Empty when the player is unknown.
    [[nodiscard]] std::string name_of(PlayerId player) const;

    /// Everyone in view at the tick of the last advance_to().
    [[nodiscard]] const std::map<PlayerId, wire::AvatarState>& in_view() const { return in_view_; }

    /// Everything heard of them about the last few ticks, as it came.
    [[nodiscard]] const std::vector<Sighting>& recent() const { return recent_; }

    [[nodiscard]] const std::vector<HeldPose>& recent_poses() const { return recent_poses_; }

    /// How old the news of those in view is, on average.
    [[nodiscard]] double average_age_ticks() const;

private:
    static constexpr std::uint32_t kRecentTicks = 8;

    [[nodiscard]] std::uint32_t age_of(std::uint32_t tick) const;
    void show(PlayerId player, const Sighting& news);

    std::uint32_t tick_ = 0;
    std::uint16_t tick_rate_hz_ = 1;
    struct Name {
        std::string text;
        CompanionRole companion;
    };
    std::map<PlayerId, Name> names_;
    std::map<PlayerId, Sighting> news_;
    std::vector<Sighting> recent_;
    std::vector<HeldPose> recent_poses_;
    std::map<PlayerId, wire::AvatarState> in_view_;
    /// Who left, and when. Datagrams about them may still be on their way.
    std::map<PlayerId, std::uint32_t> left_;
};

}  // namespace vw::client
