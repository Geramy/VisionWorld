#pragma once

#include "World.hpp"

namespace vw::planet_maker {

/// Where the water of the planet goes.
struct Water {
    enum class Hollows {
        /// Become land as high as their rim.
        Fill,
        /// Become lakes.
        KeepAsLakes,
    };
    /// Finds the way of all water to the sea, and adds it up.
    static void run(World& world, Hollows hollows);

    /// Wears the land for `rounds` while it rises by `rise`, in metres.
    static void wear(World& world, const std::vector<float>& rise, int rounds);
};

}  // namespace vw::planet_maker
