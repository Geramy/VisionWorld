#pragma once

#include <VWSchemas/movement/Avatars_generated.h>
#include <VWServer/World/PlayerSession.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::server {

/// Knows who stands still, so that others need to hear of them only now and then. It is
/// asked about everybody once in each tick, and works only when there is a new move.
class Stillness {
public:
    /// Nobody sees less than this: eyes are told in steps of a centimetre.
    static constexpr float kMetres = 0.005F;
    static constexpr float kRadians = 0.0175F;
    /// Everybody near hears so often where somebody stopped, as datagrams get lost.
    static constexpr std::uint32_t kTicksToSettle = 20;

    void look_at(const PlayerSession& session, std::uint32_t tick);

    [[nodiscard]] bool is_still(std::size_t slot) const { return seen_[slot].is_still; }
    /// In this tick they moved again. All around have to hear it at once.
    [[nodiscard]] bool starts(std::size_t slot) const { return seen_[slot].starts; }

    /// What to say about them in this tick. Whoever starts is still where they stood, and
    /// goes from there in the next tick. Those who heard nothing for a while would see them
    /// glide otherwise, as if they had left long ago.
    [[nodiscard]] const wire::AvatarState& told(std::size_t slot) const { return seen_[slot].told; }

private:
    struct Seen {
        PlayerId player{};
        /// Where they were when they last moved.
        wire::AvatarState stood{};
        wire::AvatarState told{};
        wire::AvatarState last{};
        std::uint32_t moved_at = 0;
        bool is_still = false;
        bool starts = false;
    };

    /// By slot.
    std::vector<Seen> seen_;
};

}  // namespace vw::server
