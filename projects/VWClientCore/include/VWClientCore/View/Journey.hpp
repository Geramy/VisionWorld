#pragma once

#include <cstdint>

namespace vw::client {

/// Takes the player from one place in the world to another: the view goes dark,
/// everything changes, and it lights up again when the land there has arrived.
class Journey {
public:
    /// Moves on by one frame. `visit` is the newest one the server told of, and 0 before
    /// any; `is_asking` while the server thinks about a wish to travel; `has_land` when
    /// the land of the visit that is shown can be seen. True when everything must now
    /// change to `visit`.
    bool advance(std::uint32_t visit, bool is_asking, bool has_land, float seconds);

    /// 0 in the light, and 1 when nothing can be seen.
    [[nodiscard]] float darkness() const { return darkness_; }
    /// The player must not walk while they cannot see.
    [[nodiscard]] bool is_under_way() const { return is_under_way_; }

private:
    std::uint32_t shown_visit_ = 0;
    float darkness_ = 0.0F;
    bool is_under_way_ = false;
    bool awaits_land_ = false;
    float waited_ = 0.0F;
};

}  // namespace vw::client
