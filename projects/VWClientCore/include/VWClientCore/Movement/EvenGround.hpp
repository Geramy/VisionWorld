#pragma once

#include <VWClientCore/Movement/Footing.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>

namespace vw::client {

/// The ground without its small bumps: averaged over the few metres around a place,
/// where what is near counts most.
///
/// It asks for heights on a grid that stays where it is, and keeps them. So whoever stands asks
/// for none, and whoever walks only for the few that they come near to.
template <typename Ground>
class EvenGround {
public:
    explicit EvenGround(const Ground& ground) : footing_(ground) {}

    /// Unknown land around (x, z) counts as level with it. `here` is the height of the feet
    /// at the place itself.
    [[nodiscard]] float height_at(float x, float z, float here) {
        if (const auto number = footing_.ground_number(); number != number_) {
            number_ = number;
            kept_.fill({});
        }
        const auto first_x = static_cast<std::int32_t>(std::ceil((x - kReachMetres) / kStepMetres));
        const auto first_z = static_cast<std::int32_t>(std::ceil((z - kReachMetres) / kStepMetres));
        Sums sums;
        for (auto i = first_x; i < first_x + kSteps; ++i) {
            for (auto k = first_z; k < first_z + kSteps; ++k) {
                const auto east = (static_cast<float>(i) * kStepMetres - x) / kReachMetres;
                const auto south = (static_cast<float>(k) * kStepMetres - z) / kReachMetres;
                const auto away = std::sqrt(east * east + south * south);
                if (away < 1.0F) {
                    sums.add(1.0F + std::cos(std::numbers::pi_v<float> * away), east, south,
                             kept(i, k).value_or(here) - here);
                }
            }
        }
        return here + sums.in_the_middle();
    }

private:
    static constexpr float kStepMetres = 0.75F;
    static constexpr float kReachMetres = 3.0F;
    /// So many of the grid lie within reach on each axis.
    static constexpr std::int32_t kSteps = 8;
    /// A power of two that is larger, so that none of those share a place.
    static constexpr std::int32_t kKept = 16;

    struct Kept {
        std::int32_t i = std::numeric_limits<std::int32_t>::max();
        std::int32_t k = 0;
        std::optional<float> height;
    };

    struct Sums {
        void add(float weight, float east, float south, float above) {
            weights += weight;
            easts += weight * east;
            souths += weight * south;
            aboves += weight * above;
            east_squares += weight * east * east;
            south_squares += weight * south * south;
            climbs_east += weight * east * above;
            climbs_south += weight * south * above;
        }
        /// The grid does not lie evenly around the place, which would count on a slope.
        [[nodiscard]] float in_the_middle() const {
            return (aboves - climbs_east / east_squares * easts - climbs_south / south_squares * souths) / weights;
        }

        float weights = 0.0F;
        float easts = 0.0F;
        float souths = 0.0F;
        float aboves = 0.0F;
        float east_squares = 0.0F;
        float south_squares = 0.0F;
        float climbs_east = 0.0F;
        float climbs_south = 0.0F;
    };

    [[nodiscard]] const std::optional<float>& kept(std::int32_t i, std::int32_t k) {
        auto& known = kept_[static_cast<std::size_t>((i & (kKept - 1)) * kKept + (k & (kKept - 1)))];
        if (known.i != i || known.k != k) {
            known = {i, k,
                     footing_.height_at(static_cast<float>(i) * kStepMetres, static_cast<float>(k) * kStepMetres)};
        }
        return known.height;
    }

    Footing<Ground> footing_;
    std::array<Kept, static_cast<std::size_t>(kKept* kKept)> kept_{};
    std::uint64_t number_ = 0;
};

}  // namespace vw::client
