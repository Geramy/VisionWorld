#pragma once

#include <VWPhysics/Bodies/BodyView.hpp>
#include <VWPhysics/World/WorldState.hpp>

#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace vw::loose {

/// What one person has to hear about the loose things around them in a tick. Things that move
/// come often when they are near and seldom when they are far. A thing that lies still is told
/// once, exactly, and then costs nothing.
class LooseNews {
public:
    static constexpr float kViewMetres = 60.0F;
    /// Further away than this they are told to forget it.
    static constexpr double kForgetMetres = 70.0;
    /// At 30 times a second 11 kB/s.
    static constexpr std::size_t kMostMoves = 12;
    static constexpr std::size_t kMostExact = 20;

    /// For a tick. The results hold until the next one.
    void look(const physics::WorldState& world, const globe::Place& eyes, std::uint32_t tick);

    /// Things that just came to rest or into view, to be sent so that they arrive.
    [[nodiscard]] std::span<const physics::BodyView> exact() const { return exact_; }
    /// To be sent quickly. One that is lost does not matter.
    [[nodiscard]] std::span<const physics::BodyView> moves() const { return moves_; }
    /// Not there any more, or far away.
    [[nodiscard]] std::span<const physics::BodyId> gone() const { return gone_; }
    /// Whether the person was told of the thing.
    [[nodiscard]] bool knows(physics::BodyId thing) const { return known_.contains(thing); }

private:
    struct Known {
        std::uint32_t last_told = 0;
        bool is_at_rest = false;
    };
    struct Due {
        float urgency = 0.0F;
        physics::BodyId thing{};
    };

    void find_due(const physics::WorldState& world, const globe::Place& eyes, std::uint32_t tick);
    void forget_far(const physics::WorldState& world, const globe::Place& eyes);

    std::unordered_map<physics::BodyId, Known> known_;
    std::vector<Due> new_ones_;
    std::vector<Due> due_;
    std::vector<physics::BodyView> exact_;
    std::vector<physics::BodyView> moves_;
    std::vector<physics::BodyId> gone_;
};

}  // namespace vw::loose
