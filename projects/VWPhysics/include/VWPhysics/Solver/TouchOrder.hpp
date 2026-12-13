#pragma once

#include <VWPhysics/Solver/Touch.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Touches that can be solved at the same time, as none of their things that can be pushed
/// is in two of them.
struct Phase {
    std::uint32_t first_touch = 0;
    std::uint32_t last_touch = 0;
    /// These found no phase of their own and have to be solved one after the other.
    bool is_in_turn = false;
};

/// Sorts touches into phases. It depends only on the order in which the touches of a group
/// come, not on what other groups are sorted along with it.
class TouchOrder {
public:
    /// `motions` is how many there are in the world.
    void sort(std::span<const Touch> touches, std::size_t motions);

    /// The motion of each member, also of those that cannot be pushed. The first member
    /// stands for what never moves.
    [[nodiscard]] std::span<const std::uint32_t> members() const { return members_; }
    /// Phase by phase. `a` and `b` are places among the members.
    [[nodiscard]] std::span<const Touch> touches() const { return sorted_; }
    /// Those of two free things come first, then the few that found no place, then those with
    /// something firm, which so has the last word.
    [[nodiscard]] std::span<const Phase> phases() const { return phases_; }

private:
    static constexpr std::uint32_t kColours = 64;
    static constexpr std::uint32_t kNoColour = kColours;
    static constexpr std::uint32_t kFirmColours = kColours + 1;
    static constexpr std::uint32_t kAllColours = kFirmColours + kColours;

    /// One bit for each colour that a member has already.
    struct Colours {
        std::uint64_t loose = 0;
        std::uint64_t firm = 0;
    };

    [[nodiscard]] std::uint32_t member_for(std::uint32_t motion);
    [[nodiscard]] std::uint32_t colour_for(const Touch& touch);
    void sort_by_colour();

    std::vector<std::uint32_t> members_;
    std::vector<Colours> taken_;
    std::vector<Touch> touches_;
    std::vector<std::uint32_t> colours_;
    std::vector<Touch> sorted_;
    std::vector<Phase> phases_;
    /// Where a motion is among the members. 0 for those that are not.
    std::vector<std::uint32_t> places_;
};

}  // namespace vw::physics
