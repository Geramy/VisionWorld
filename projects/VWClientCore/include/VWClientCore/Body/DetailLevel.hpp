#pragma once

#include <VWShared/Avatar/Skeleton.hpp>

#include <array>
#include <cstddef>

namespace vw::client {

/// How many may be drawn in each level but the last or a finer one, however close they come. The
/// first three have faces that move, and PeoplePass has room for 72 of those.
struct DetailLimits {
    using PerLevel = std::array<std::size_t, avatar::Skeleton::kLevels.size() - 1>;
    PerLevel most_people{10, 50, 60, 256, 256};

    /// Time goes into triangles when many are in view, so then fewer are fine. With few
    /// there is time to spare.
    static DetailLimits with_in_view(float people);

    /// So many times as many people, as far as there is room for moving faces.
    [[nodiscard]] DetailLimits times(float share) const;
};

/// Which version of a person is drawn: 0 is the finest. The distances are those of
/// "budgets" in tools/avatar/skeleton.json. They were chosen by how large triangles and wrong
/// outlines are on the screen, so they count for a person of life size in a picture with
/// kPixelsPerMetre. A giant is as fine from further away, and somebody in a coarser picture is
/// plain from nearer.
class DetailLevel {
public:
    using Number = std::size_t;

    /// So many pixels cover a metre that is one metre away, in the middle of a headset's view:
    /// 32 for each degree.
    static constexpr float kPixelsPerMetre = 1833.0F;

    /// `rank` is how many others are nearer.
    static Number at(float metres_away, std::size_t rank, const DetailLimits& limits = {});

    /// The same for someone who was at `last`. They keep it until they are clearly
    /// nearer or further, so that nobody flickers between two.
    static Number next(Number last, float metres_away, std::size_t rank, const DetailLimits& limits = {});

    /// Which of `count` versions of somebody stands for `level`. Files of before have four.
    static constexpr Number among(std::size_t count, Number level) {
        constexpr auto kLast = avatar::Skeleton::kLevels.size() - 1;
        return (level * (count - 1) + kLast / 2) / kLast;
    }
};

/// Someone who may be on the way from one level to another.
struct DetailChange {
    DetailLevel::Number now = 0;
    DetailLevel::Number before = 0;
    /// From 0, where all is still as before, to 1.
    float share = 1.0F;
};

}  // namespace vw::client
