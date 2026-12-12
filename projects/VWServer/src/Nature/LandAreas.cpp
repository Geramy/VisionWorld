#include <VWServer/Nature/LandAreas.hpp>

#include <VWServer/Nature/ExactMath.hpp>

#include <cmath>
#include <limits>

namespace vw::server {
namespace {

constexpr auto kApart = 24'000.0;
constexpr auto kScatter = 0.6 * kApart;
/// The start lies near the east coast of its continent.
constexpr auto kFirstX = -7'500.0;
constexpr auto kFirstZ = 1'500.0;

double share_of(std::uint64_t bits) {
    return static_cast<double>(bits & 0xFFFF) / 65'536.0;
}

LandAreas::Kind kind_for(double chance) {
    if (chance < 0.16) {
        return LandAreas::Kind::Giant;
    }
    if (chance < 0.52) {
        return LandAreas::Kind::Continent;
    }
    return chance < 0.78 ? LandAreas::Kind::Islands : LandAreas::Kind::OpenSea;
}

double radius_of(LandAreas::Kind kind, double chance) {
    switch (kind) {
        case LandAreas::Kind::Giant:
            return 20'500.0 + 4'500.0 * chance;
        case LandAreas::Kind::Continent:
            return 8'500.0 + 7'000.0 * chance;
        default:
            return 12'000.0;
    }
}

}  // namespace

LandAreas::Area LandAreas::area(const LandAreaId& id) const {
    if (id == LandAreaId{}) {
        return {id, Kind::Continent, kFirstX, kFirstZ, 14'000.0};
    }
    const auto bits = noise_.bits(id.x, id.z, 900);
    // The areas around the first leave it room, so that the start is never at a border.
    const auto is_beside_first = std::abs(id.x) <= 1 && std::abs(id.z) <= 1;
    const auto scatter = is_beside_first ? 0.2 * kApart : kScatter;
    auto kind = kind_for(share_of(bits >> 32));
    if (is_beside_first && kind == Kind::Giant) {
        kind = Kind::Islands;
    }
    const auto shifted = (id.x & 1) != 0 ? 0.5 * kApart : 0.0;
    return {id, kind,
            kFirstX + static_cast<double>(id.x) * kApart + (share_of(bits) - 0.5) * scatter,
            kFirstZ + static_cast<double>(id.z) * kApart + shifted +
                (share_of(bits >> 16) - 0.5) * scatter,
            radius_of(kind, share_of(bits >> 48))};
}

LandAreas::Spot LandAreas::at(double x, double z) const {
    const auto bent_x = x + 1'500.0 * noise_.waves(x, z, 9'000.0, 2, 0.5, 910);
    const auto bent_z = z + 1'500.0 * noise_.waves(x, z, 9'000.0, 2, 0.5, 920);
    const auto column = static_cast<std::int64_t>(std::floor((bent_x - kFirstX) / kApart + 0.5));
    const auto row = static_cast<std::int64_t>(std::floor((bent_z - kFirstZ) / kApart + 0.5));

    // A larger radius pushes the border towards the neighbour, and the borders stay lines.
    Area first;
    Area second;
    auto first_reach = std::numeric_limits<double>::max();
    auto second_reach = first_reach;
    auto squared = 0.0;
    for (auto i = column - 2; i <= column + 2; ++i) {
        for (auto j = row - 2; j <= row + 2; ++j) {
            const auto other = area({i, j});
            const auto away = (bent_x - other.x) * (bent_x - other.x) +
                              (bent_z - other.z) * (bent_z - other.z);
            const auto reach = away - other.radius * other.radius;
            if (reach < first_reach) {
                second = first;
                second_reach = first_reach;
                first = other;
                first_reach = reach;
                squared = away;
            } else if (reach < second_reach) {
                second = other;
                second_reach = reach;
            }
        }
    }
    const auto gap = exact::length(first.x - second.x, first.z - second.z);
    return {first, (second_reach - first_reach) / (2.0 * gap), std::sqrt(squared)};
}

}  // namespace vw::server
