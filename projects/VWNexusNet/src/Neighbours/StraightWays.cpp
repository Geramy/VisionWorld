#include <VWNexusNet/Neighbours/StraightWays.hpp>

#include <algorithm>

namespace vw::nexus {

void StraightWays::replace(const std::map<TunnelAddress, PlayerId>& players) {
    std::erase_if(ways_, [&](const auto& entry) {
        const auto found = players.find(entry.first);
        return found == players.end() || found->second != entry.second.player;
    });
    for (const auto& [address, player] : players) {
        ways_.try_emplace(address, Way{.player = player});
    }
}

std::optional<std::pair<PlayerId, ByteView>> StraightWays::take(TunnelAddress from,
                                                                ByteView datagram, TimePoint now) {
    const auto found = ways_.find(from);
    if (found == ways_.end() || datagram.empty()) {
        return std::nullopt;
    }
    auto& way = found->second;
    way.heard_at = now;
    if (datagram.front() == kGreeting) {
        if (datagram.size() == Greeting{}.size() && datagram.back() == std::byte{1}) {
            way.was_heard_at = now;
        }
        return std::nullopt;
    }
    if (now - way.second_began >= std::chrono::seconds{1}) {
        way.second_began = now;
        way.frames = 0;
    }
    if (way.frames == kFramesPerSecond) {
        return std::nullopt;
    }
    ++way.frames;
    return std::pair{way.player, datagram};
}

std::optional<TunnelAddress> StraightWays::way_to(PlayerId player, TimePoint now) const {
    const auto found = std::ranges::find_if(
        ways_, [&](const auto& entry) { return entry.second.player == player; });
    if (found == ways_.end() || !is_recent(found->second.heard_at, now) ||
        !is_recent(found->second.was_heard_at, now)) {
        return std::nullopt;
    }
    return found->first;
}

}  // namespace vw::nexus
