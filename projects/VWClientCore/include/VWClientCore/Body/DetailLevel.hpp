#pragma once

#include <array>
#include <cstddef>

namespace vw::client {

/// How many may be drawn in each level but the last, however close they come. Levels 0
/// and 1 have faces that move, and PeoplePass has room for 64 of those.
struct DetailLimits {
    std::array<std::size_t, 3> most_people{10, 50, 256};

    /// Time goes into triangles when many are in view, so then fewer are fine. With few
    /// there is time to spare.
    static DetailLimits with_in_view(float people);

    /// So many times as many people, as far as there is room for moving faces.
    [[nodiscard]] DetailLimits times(float share) const;
};

/// Which version of a person is drawn: 0 is the finest. The distances are those of
/// "budgets" in tools/avatar/skeleton.json, for a person of life size; a giant is as
/// fine from further away.
class DetailLevel {
public:
    using Number = std::size_t;

    /// `rank` is how many others are nearer.
    static Number at(float metres_away, std::size_t rank, const DetailLimits& limits = {});

    /// The same for someone who was at `last`. They keep it until they are clearly
    /// nearer or further, so that nobody flickers between two.
    static Number next(Number last, float metres_away, std::size_t rank, const DetailLimits& limits = {});

private:
    static constexpr std::array kUpToMetres{4.0F, 12.0F, 40.0F};
};

/// Someone who may be on the way from one level to another.
struct DetailChange {
    DetailLevel::Number now = 0;
    DetailLevel::Number before = 0;
    /// From 0, where all is still as before, to 1.
    float share = 1.0F;
};

}  // namespace vw::client
