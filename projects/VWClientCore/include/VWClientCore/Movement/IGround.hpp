#pragma once

#include <cstdint>
#include <optional>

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
    /// Only the height at() has, which may cost much less. Empty where no land has arrived.
    [[nodiscard]] std::optional<float> height_at(float x, float z) const { return derived().do_height_at(x, z); }
    /// Another one whenever the ground or the water may have changed, for those who keep heights.
    [[nodiscard]] std::uint64_t number() const { return derived().do_number(); }
    [[nodiscard]] float sea_level() const { return derived().do_sea_level(); }
    /// The surface of the water, whether or not the land is above it: that of a river or a
    /// lake, or else that of the sea.
    [[nodiscard]] float water_at(float x, float z) const { return derived().do_water_at(x, z); }

private:
    friend Derived;
    IGround() = default;

    [[nodiscard]] std::optional<float> do_height_at(float x, float z) const {
        const auto point = at(x, z);
        return point.is_known ? std::optional{point.height} : std::nullopt;
    }
    /// For ground that stays as it is.
    [[nodiscard]] std::uint64_t do_number() const { return 0; }
    /// For land without rivers.
    [[nodiscard]] float do_water_at(float /*x*/, float /*z*/) const { return sea_level(); }

    [[nodiscard]] const Derived& derived() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::client
