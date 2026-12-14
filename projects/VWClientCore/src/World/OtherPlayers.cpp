#include <VWClientCore/World/OtherPlayers.hpp>

#include <VWShared/Avatar/CoarsePoseWire.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

using packets::VWAvatarsPacket;

/// Nobody is taken further than this on a guess.
constexpr float kMaxGuessMetres = 100.0F;

wire::AvatarState moved_on(const wire::AvatarState& avatar, float seconds) {
    const auto& velocity = avatar.velocity();
    if (!(length(velocity) * seconds <= kMaxGuessMetres)) {
        return avatar;
    }
    const auto position = moved_by(avatar.position(), {velocity.x() * seconds, velocity.y() * seconds,
                                                       velocity.z() * seconds});
    return {avatar.player_id(), avatar.sequence(), position,
            velocity,           avatar.yaw(),      avatar.scale()};
}

}  // namespace

void OtherPlayers::joined(PlayerId player, std::string display_name, CompanionRole companion) {
    names_.insert_or_assign(player, Name{std::move(display_name), companion});
    left_.erase(player);
}

void OtherPlayers::left(PlayerId player) {
    names_.erase(player);
    news_.erase(player);
    in_view_.erase(player);
    std::erase_if(recent_, [&](const auto& news) { return PlayerId{news.avatar.player_id()} == player; });
    std::erase_if(recent_poses_, [&](const auto& pose) { return pose.player == player; });
    left_.insert_or_assign(player, tick_);
}

void OtherPlayers::advance_to(std::uint32_t tick, std::uint16_t tick_rate_hz) {
    tick_ = tick;
    tick_rate_hz_ = tick_rate_hz;
    const auto is_over = [this](std::uint32_t since) {
        return age_of(since) > VWAvatarsPacket::kForgetAfterTicks;
    };
    std::erase_if(left_, [&](const auto& entry) { return is_over(entry.second); });
    std::erase_if(news_, [&](const auto& entry) { return is_over(entry.second.tick); });
    std::erase_if(recent_, [&](const auto& news) { return age_of(news.tick) > kRecentTicks; });
    std::erase_if(recent_poses_, [&](const auto& pose) { return age_of(pose.told_tick) > kRecentTicks; });
    std::erase_if(in_view_, [&](const auto& entry) { return !news_.contains(entry.first); });
    for (const auto& [player, news] : news_) {
        show(player, news);
    }
}

void OtherPlayers::heard_of(std::span<const wire::AvatarState> avatars, PlayerId self,
                            std::uint32_t tick) {
    for (const auto& avatar : avatars) {
        const PlayerId player{avatar.player_id()};
        if (player == self || left_.contains(player)) {
            continue;
        }
        recent_.push_back({avatar, tick});
        const auto known = news_.find(player);
        if (known == news_.end() || age_of(tick) < age_of(known->second.tick)) {
            show(player, news_.insert_or_assign(player, Sighting{avatar, tick}).first->second);
        }
    }
}

void OtherPlayers::heard_poses(std::span<const wire::CoarsePose> poses, PlayerId self, std::uint32_t tick) {
    using avatar::CoarsePoseWire;
    for (const auto& pose : poses) {
        const PlayerId player{pose.player_id()};
        const auto body = CoarsePoseWire::read(pose);
        if (body && player != self && !left_.contains(player)) {
            recent_poses_.push_back({player, tick - CoarsePoseWire::age_of(pose), tick, *body});
        }
    }
}

std::string OtherPlayers::name_of(PlayerId player) const {
    const auto found = names_.find(player);
    return found == names_.end() ? std::string{} : found->second.text;
}

CompanionRole OtherPlayers::companion_of(PlayerId player) const {
    const auto found = names_.find(player);
    return found == names_.end() ? CompanionRole::None : found->second.companion;
}

double OtherPlayers::average_age_ticks() const {
    double total = 0.0;
    for (const auto& [player, news] : news_) {
        total += age_of(news.tick);
    }
    return news_.empty() ? 0.0 : total / static_cast<double>(news_.size());
}

/// The difference stays correct when the counter wraps around.
std::uint32_t OtherPlayers::age_of(std::uint32_t tick) const {
    return tick_ - tick;
}

void OtherPlayers::show(PlayerId player, const Sighting& news) {
    const auto ticks = std::min(age_of(news.tick), VWAvatarsPacket::kMaxTicksBetweenUpdates);
    const auto seconds = static_cast<float>(ticks) / static_cast<float>(tick_rate_hz_);
    in_view_.insert_or_assign(player, moved_on(news.avatar, seconds));
}

}  // namespace vw::client
