#include <VWServer/Nature/LandPlan.hpp>

#include <VWServer/Nature/ExactMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

using exact::length;
using exact::step;

constexpr auto kCoastX = 150.0;
constexpr auto kRangeZ = -760.0;

/// How much of an area wants to be land, by its kind.
double land_share(const LandAreas::Spot& spot, double chain) {
    const auto inside = std::min((spot.to_border - 2'600.0) / 6'000.0,
                                 (0.82 * spot.area.radius - spot.to_middle) / 6'500.0);
    switch (spot.area.kind) {
        case LandAreas::Kind::Giant:
        case LandAreas::Kind::Continent:
            return std::clamp(inside, -1.0, 0.5);
        case LandAreas::Kind::Islands:
            return std::min(inside, 0.0) - 0.75 + 0.85 * chain;
        default:
            return -1.6;
    }
}

}  // namespace

LandPlan::LandPlan(std::uint64_t seed)
    : noise_(seed),
      areas_(seed),
      lie_at_coast_(plain_lie(kCoastX, 0.0, areas_.at(kCoastX, 0.0))),
      line_at_range_(range_line(0.0, kRangeZ)) {}

double LandPlan::plain_lie(double x, double z, const LandAreas::Spot& spot) const {
    const auto chain = spot.area.kind == LandAreas::Kind::Islands
                           ? 1.0 - step(0.0, 0.22, std::abs(range_line(x, z)))
                           : 0.0;
    const auto ragged = 900.0 * noise_.waves(x, z, 1'700.0, 5, 0.55, 125);
    const auto strait = 1'900.0 + 1'300.0 * noise_.waves(x, z, 6'000.0, 2, 0.5, 120);
    // Bites bays out of what would be a disc.
    const auto bays = 4'200.0 * step(-0.5, 0.7, noise_.waves(x, z, 10'000.0, 2, 0.5, 130));
    return std::min({land_share(spot, chain) + 1.15 * noise_.waves(x, z, 11'000.0, 9, 0.53, 100),
                     (spot.to_border - strait - ragged) / 1'500.0,
                     (spot.area.radius - 800.0 - bays - ragged - spot.to_middle) / 2'000.0});
}

double LandPlan::lie(double x, double z) const {
    const auto spot = areas_.at(x, z);
    // Whatever the noise says, the sea is at its deepest at every border and outside.
    const auto limit =
        std::min((spot.to_border - kOnlySea) / 300.0, (spot.area.radius - spot.to_middle) / 300.0) -
        1.2;
    if (limit <= -1.2) {
        return limit;
    }
    auto lie = plain_lie(x, z, spot);
    const auto away = length(x - kCoastX, z);
    if (away < 5'000.0) {
        const auto near = 1.0 - step(0.0, 5'000.0, away);
        const auto beside = 1.0 - step(200.0, 1'600.0, away);
        lie -= lie_at_coast_ * near + beside * (x - kCoastX) / 900.0;
    }
    return std::min(lie, limit);
}

double LandPlan::sea_bed(double lie) {
    return std::max(kDeepest, lie * 60.0);
}

double LandPlan::range_line(double x, double z) const {
    const auto bent_x = x + 1'500.0 * noise_.waves(x, z, 4'000.0, 3, 0.5, 200);
    const auto bent_z = z + 1'500.0 * noise_.waves(x, z, 4'000.0, 3, 0.5, 210);
    return noise_.wave(bent_x / 15'000.0, bent_z / 15'000.0, 220);
}

double LandPlan::rise(double x, double z, double lie) const {
    const auto from_start = length(x, z);
    const auto near = 1.0 - step(0.0, 5'000.0, length(x, z - kRangeZ));
    const auto line = std::abs(range_line(x, z) - line_at_range_ * near);

    const auto has_range = std::max(step(-0.3, 0.1, noise_.waves(x, z, 17'000.0, 2, 0.5, 230)),
                                    1.0 - step(1'500.0, 4'000.0, from_start));
    // Ranges fade towards most coasts and stand highest inland.
    const auto inland = std::max(0.25 + 0.75 * step(0.05, 0.7, lie),
                                 1.0 - step(800.0, 3'000.0, from_start));
    const auto crest = has_range * inland * (1.0 - step(0.0, 0.17, line));
    const auto foot = has_range * inland * (1.0 - step(0.0, 0.5, line));
    const auto peaks = 1.0 + 0.75 * noise_.waves(x, z, 2'600.0, 2, 0.5, 340);

    const auto hills = step(-0.2, 0.8, noise_.waves(x, z, 5'000.0, 3, 0.5, 300));
    const auto rough = 1.0 + 0.6 * noise_.waves(x, z, 700.0, 3, 0.6, 320);
    const auto rise = 1.1 + 13.0 * hills * hills + 9.0 * foot * foot + 46.0 * crest * crest * peaks;
    return std::max(0.2, rise * rough * step(160.0, 420.0, from_start));
}

double LandPlan::softness(double x, double z) const {
    return std::max(0.3, 1.0 + 0.45 * noise_.waves(x, z, 1'300.0, 3, 0.5, 330));
}

double LandPlan::rain(double x, double z) const {
    return 0.15 + 1.1 * moisture(x, z);
}

double LandPlan::warmth(double x, double z) const {
    return std::clamp(0.5 + 0.65 * noise_.waves(x, z, 60'000.0, 3, 0.4, 400), 0.0, 1.0);
}

double LandPlan::moisture(double x, double z) const {
    return std::clamp(0.55 + 0.7 * noise_.waves(x, z, 22'000.0, 4, 0.5, 410), 0.0, 1.0);
}

}  // namespace vw::server
