#include <VWServer/Neighbours/NeighbourPicker.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <map>
#include <tuple>

namespace vw::server {
namespace {

/// Whoever is linked counts as this much nearer, so that two people at about the same
/// distance do not take turns.
constexpr float kLinkedHeadStart = 5.0F;
/// The same for two of whom one may speak.
constexpr float kSpeakerHeadStart = 10.0F;

}  // namespace

std::vector<NeighbourPicker::ClosePair> NeighbourPicker::close_pairs(
    std::span<const Candidate> candidates) const {
    std::vector<ClosePair> close;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        for (std::size_t j = i + 1; j < candidates.size(); ++j) {
            const auto& one = candidates[i];
            const auto& other = candidates[j];
            const auto metres = length(offset_between(one.position, other.position));
            if (metres > kKeepsWithinMetres) {
                continue;
            }
            const Pair players = std::minmax(one.player, other.player);
            const auto is_linked = pairs_.contains(players);
            if (is_linked || metres <= kLinksWithinMetres) {
                const auto has_speaker = one.may_speak || other.may_speak;
                close.push_back({metres - (is_linked ? kLinkedHeadStart : 0.0F) -
                                     (has_speaker ? kSpeakerHeadStart : 0.0F),
                                 players});
            }
        }
    }
    return close;
}

void NeighbourPicker::take_nearest(std::vector<ClosePair> close) {
    std::ranges::sort(close, {}, [](const ClosePair& pair) {
        return std::tuple{pair.metres, pair.players};
    });
    std::map<PlayerId, std::size_t> links;
    pairs_.clear();
    for (const auto& [metres, players] : close) {
        auto& one = links[players.first];
        auto& other = links[players.second];
        if (one < net::Neighbour::kMost && other < net::Neighbour::kMost) {
            ++one;
            ++other;
            pairs_.insert(players);
        }
    }
}

}  // namespace vw::server
