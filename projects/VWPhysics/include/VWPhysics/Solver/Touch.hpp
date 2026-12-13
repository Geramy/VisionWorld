#pragma once

#include <cstdint>

namespace vw::physics {

/// Who a manifold holds apart.
struct Touch {
    /// Where the two are among the motions. The first motion stands for everything that
    /// never moves.
    std::uint32_t a = 0;
    std::uint32_t b = 0;
    /// Its place among the manifolds of pairs, or among those with the land.
    std::uint32_t manifold = 0;
    /// Who can be pushed.
    bool is_a_free = false;
    bool is_b_free = false;
    bool is_with_ground = false;
    bool unused = false;
};
static_assert(sizeof(Touch) == 16);

/// Things that hang together by touching, and the touches between them.
struct Group {
    std::uint32_t first_touch = 0;
    std::uint32_t last_touch = 0;
    std::uint32_t first_member = 0;
    std::uint32_t last_member = 0;
};

}  // namespace vw::physics
