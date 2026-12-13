#include <VWShared/Land/CityUses.hpp>

#include <algorithm>

namespace vw::land {
namespace {

std::int32_t corner_for(std::int32_t middle) {
    constexpr std::int64_t kFirst = std::numeric_limits<std::int32_t>::min();
    return static_cast<std::int32_t>(std::clamp(std::int64_t{middle} - CitySquare::kPerSide / 2,
                                                kFirst, std::int64_t{CitySquare::kLastCorner}));
}

}  // namespace

CitySquare CitySquare::around(const CityPlace& middle) {
    return {{.x = corner_for(middle.x), .z = corner_for(middle.z)}};
}

std::optional<std::size_t> CitySquare::index_of(const CityPlace& place) const {
    const auto x = std::int64_t{place.x} - corner.x;
    const auto z = std::int64_t{place.z} - corner.z;
    return x >= 0 && x < kPerSide && z >= 0 && z < kPerSide
               ? std::optional{static_cast<std::size_t>(z * kPerSide + x)}
               : std::nullopt;
}

}  // namespace vw::land
