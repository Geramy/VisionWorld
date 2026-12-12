#pragma once

namespace vw::client {

/// The ground at one place.
struct GroundPoint {
    float height = 0.0F;
    /// Metres it climbs for each metre towards +x and +z.
    float rise_x = 0.0F;
    float rise_z = 0.0F;
    /// False where no land has arrived. The rest means nothing then.
    bool is_known = true;
};

/// The land under the player, wherever it comes from. Places are metres from where
/// the player entered the world.
template <typename Derived>
class IGround {
public:
    [[nodiscard]] GroundPoint at(float x, float z) const { return derived().do_at(x, z); }
    [[nodiscard]] float sea_level() const { return derived().do_sea_level(); }

private:
    friend Derived;
    IGround() = default;

    [[nodiscard]] const Derived& derived() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::client
