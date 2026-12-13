#include "SurfaceNormals.hpp"

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <numeric>

namespace vw::client {

using namespace body;

namespace {

constexpr float kWhole = 32767.0F;

/// Place and normal as one number, which is the same for points that are alike.
auto key_of(const PersonFile::Point& point) {
    struct Key {
        std::uint64_t place;
        std::uint32_t normal;
        auto operator<=>(const Key&) const = default;
    };
    const auto& [x, y, z] = point.place;
    return Key{(std::uint64_t{x} << 32U) | (std::uint64_t{y} << 16U) | z,
               std::bit_cast<std::uint32_t>(point.normal)};
}

}  // namespace

SurfaceNormals::SurfaceNormals(const PersonFile& person) : person_(person), first_alike_(person.points().size()) {
    const auto& points = person.points();
    std::iota(first_alike_.begin(), first_alike_.end(), 0U);
    for (const auto& level : person.levels()) {
        std::vector<std::uint32_t> order(level.points.count);
        std::iota(order.begin(), order.end(), level.points.first);
        std::ranges::sort(order, [&](std::uint32_t a, std::uint32_t b) {
            const auto first = key_of(points[a]);
            const auto second = key_of(points[b]);
            return first != second ? first < second : a < b;
        });
        for (std::size_t i = 1; i < order.size(); ++i) {
            if (key_of(points[order[i]]) == key_of(points[order[i - 1]])) {
                first_alike_[order[i]] = first_alike_[order[i - 1]];
            }
        }
    }
}

std::vector<avatar::Vector3> SurfaceNormals::of(std::span<const avatar::Vector3> places) const {
    std::vector<Vector3> sums(places.size());
    for (const auto& level : person_.levels()) {
        for (const auto& range : {level.solid, level.cut, level.soft}) {
            const auto corners = std::span{person_.indices()}.subspan(range.first, range.count);
            for (std::size_t i = 0; i + 2 < corners.size(); i += 3) {
                const auto a = level.points.first + corners[i];
                const auto b = level.points.first + corners[i + 1];
                const auto c = level.points.first + corners[i + 2];
                const auto normal = cross(places[b] - places[a], places[c] - places[a]);
                for (const auto corner : {a, b, c}) {
                    auto& sum = sums[first_alike_[corner]];
                    sum = sum + normal;
                }
            }
        }
    }
    std::vector<Vector3> normals(places.size());
    for (std::size_t i = 0; i < normals.size(); ++i) {
        normals[i] = unit(sums[first_alike_[i]]);
    }
    return normals;
}

std::array<std::int16_t, 2> SurfaceNormals::fold(const Vector3& normal) {
    const auto flat = normal * (1.0F / std::max(std::abs(normal.x) + std::abs(normal.y) + std::abs(normal.z), 1e-9F));
    auto x = flat.x;
    auto y = flat.y;
    if (flat.z < 0.0F) {
        x = std::copysign(1.0F - std::abs(flat.y), flat.x);
        y = std::copysign(1.0F - std::abs(flat.x), flat.y);
    }
    const auto whole = [](float share) {
        return static_cast<std::int16_t>(std::lround(std::clamp(share, -1.0F, 1.0F) * kWhole));
    };
    return {whole(x), whole(y)};
}

Vector3 SurfaceNormals::unfold(const std::array<std::int16_t, 2>& folded) {
    const auto x = static_cast<float>(folded[0]) / kWhole;
    const auto y = static_cast<float>(folded[1]) / kWhole;
    const auto z = 1.0F - std::abs(x) - std::abs(y);
    const auto below = std::max(-z, 0.0F);
    return unit(Vector3{x - std::copysign(below, x), y - std::copysign(below, y), z});
}

}  // namespace vw::client
