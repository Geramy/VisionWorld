#pragma once

#include <cstddef>

namespace vw::physics {

/// The part of a stage that one back end or one thread does: whole units from `first` up to
/// `last`. A unit is a pair, a ray, a thing, or a group of things that touch each other.
/// Groups do not touch, so who does which, and when, changes no result.
struct Share {
    std::size_t first = 0;
    std::size_t last = 0;

    [[nodiscard]] constexpr std::size_t size() const { return last - first; }
};

}  // namespace vw::physics
