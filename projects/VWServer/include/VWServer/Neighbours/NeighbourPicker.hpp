#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Core/Ids.hpp>
#include <VWShared/Neighbours/Neighbour.hpp>

#include <concepts>
#include <cstddef>
#include <functional>
#include <set>
#include <span>
#include <utility>
#include <vector>

namespace vw::server {

/// Decides whose devices are linked with each other: the nearest, a limited number for
/// each, and always both ways. A link is there before two people can hear each other, and
/// it carries their movements as well.
class NeighbourPicker {
public:
    struct Candidate {
        PlayerId player;
        wire::WorldPosition position;
        /// Has the microphone on. Missing a voice is worse than missing a gesture.
        bool may_speak = false;
    };

    /// The smaller player first.
    using Pair = std::pair<PlayerId, PlayerId>;
    using Pairs = std::set<Pair>;

    /// Voices reach 25 m; see Earshot. The rest is the time that a link needs to open.
    static constexpr float kLinksWithinMetres = 40.0F;
    static constexpr float kKeepsWithinMetres = 55.0F;

    /// Picks anew. `may_meet(one, other)` is false for people who must not be linked.
    template <std::predicate<PlayerId, PlayerId> MayMeet>
    const Pairs& pick(std::span<const Candidate> candidates, MayMeet&& may_meet) {
        auto close = close_pairs(candidates);
        std::erase_if(close, [&](const ClosePair& pair) {
            return !std::invoke(may_meet, pair.players.first, pair.players.second);
        });
        take_nearest(std::move(close));
        return pairs_;
    }

    [[nodiscard]] const Pairs& pairs() const { return pairs_; }

private:
    struct ClosePair {
        /// Less for those who should come first.
        float metres;
        Pair players;
    };

    /// Those who could be linked.
    [[nodiscard]] std::vector<ClosePair> close_pairs(std::span<const Candidate> candidates) const;
    void take_nearest(std::vector<ClosePair> close);

    Pairs pairs_;
};

}  // namespace vw::server
