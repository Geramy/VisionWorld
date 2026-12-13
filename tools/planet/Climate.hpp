#pragma once

#include "World.hpp"

namespace vw::planet_maker {

/// Works out how warm it is and how much it rains, from where land and mountains lie. Winds
/// take up water over the sea and lose it on the way, most where they climb.
struct Climate {
    static void settle(World& world);
};

}  // namespace vw::planet_maker
