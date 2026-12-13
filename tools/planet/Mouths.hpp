#pragma once

#include "World.hpp"

namespace vw::planet_maker {

/// What great rivers do to the land around them.
struct Mouths {
    /// Where they meet the sea they have built land of their own, and split into arms.
    static void make_deltas(World& world);
    /// Their valleys are green, the larger the river the wider.
    static void make_green(World& world);
};

}  // namespace vw::planet_maker
