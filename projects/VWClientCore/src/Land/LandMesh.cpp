#include <VWClientCore/Land/LandMesh.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <optional>

namespace vw::client {
namespace {

constexpr auto kSide = static_cast<std::int64_t>(LandMesh::kPointsPerSide);
constexpr auto kLast = kSide - 1;

/// A chunk with the land beside it, as far as that is known.
class Surroundings {
public:
    Surroundings(const TerrainChunk& chunk, const TerrainMap& land)
        : chunk_(chunk), land_(land), cell_metres_(static_cast<float>(chunk.id().cell_metres())) {}

    /// Over four cells, because heights are whole centimetres and shorter slopes
    /// would show the steps.
    [[nodiscard]] float rise_x(std::int64_t x, std::int64_t z) const {
        return rise(x, [&](std::int64_t at) { return height(at, z); });
    }
    [[nodiscard]] float rise_z(std::int64_t x, std::int64_t z) const {
        return rise(z, [&](std::int64_t at) { return height(x, at); });
    }

private:
    static constexpr std::int64_t kReach = 2;

    template <typename HeightAt>
    [[nodiscard]] float rise(std::int64_t at, const HeightAt& height_at) const {
        auto from = at - kReach;
        auto to = at + kReach;
        auto low = height_at(from);
        auto high = height_at(to);
        if (!low) {
            from = 0;
            low = height_at(from);
        }
        if (!high) {
            to = kLast;
            high = height_at(to);
        }
        return (*high - *low) / (static_cast<float>(to - from) * cell_metres_);
    }

    [[nodiscard]] std::optional<float> height(std::int64_t x, std::int64_t z) const {
        if (x >= 0 && x <= kLast && z >= 0 && z <= kLast) {
            return chunk_.sample(static_cast<std::size_t>(x), static_cast<std::size_t>(z));
        }
        // The rows and columns of the land beside need not go on in the same direction.
        const auto direction =
            chunk_.id().direction_at({static_cast<double>(x), static_cast<double>(z)});
        return land_.height_at(position_of(globe::Place::above(direction, 0.0)));
    }

    const TerrainChunk& chunk_;
    const TerrainMap& land_;
    float cell_metres_;
};

std::size_t grid_point(const LandMesh::Place& place) {
    return place.z * LandMesh::kPointsPerSide + place.x;
}

/// Lower than any neighbour can draw the edge near `point`, whatever its cells.
float skirt_height(const TerrainChunk& chunk, std::size_t side, std::size_t along) {
    constexpr std::size_t kLargestCell = std::size_t{1} << (LandMesh::kLevels - 1);
    constexpr float kMarginMetres = 0.1F;
    const auto from = along - std::min(along, kLargestCell);
    const auto to = std::min(along + kLargestCell, LandMesh::kPointsPerSide - 1);
    const auto first_of_side = LandMesh::kGridPoints + side * LandMesh::kPointsPerSide;
    auto lowest = std::numeric_limits<float>::max();
    for (auto i = from; i <= to; ++i) {
        const auto place = LandMesh::place_of(first_of_side + i);
        lowest = std::min(lowest, chunk.sample(place.x, place.z));
    }
    return lowest - kMarginMetres;
}

}  // namespace

LandMesh::Place LandMesh::place_of(std::size_t point) {
    if (point < kGridPoints) {
        return {point % kPointsPerSide, point / kPointsPerSide};
    }
    const auto along = (point - kGridPoints) % kPointsPerSide;
    constexpr auto kEnd = kPointsPerSide - 1;
    switch ((point - kGridPoints) / kPointsPerSide) {
        case 0:
            return {along, 0};
        case 1:
            return {along, kEnd};
        case 2:
            return {0, along};
        default:
            return {kEnd, along};
    }
}

std::vector<LandVertex> LandMesh::points(const TerrainChunk& chunk, const TerrainMap& land) {
    const Surroundings around{chunk, land};
    std::vector<LandVertex> points;
    points.reserve(kPoints);
    for (std::int64_t z = 0; z < kSide; ++z) {
        for (std::int64_t x = 0; x < kSide; ++x) {
            points.push_back({chunk.sample(static_cast<std::size_t>(x), static_cast<std::size_t>(z)),
                              around.rise_x(x, z), around.rise_z(x, z)});
        }
    }
    for (std::size_t side = 0; side < 4; ++side) {
        for (std::size_t along = 0; along < kPointsPerSide; ++along) {
            auto point = points[grid_point(place_of(points.size()))];
            point.height = skirt_height(chunk, side, along);
            points.push_back(point);
        }
    }
    return points;
}

std::vector<std::uint32_t> LandMesh::triangles(std::size_t level) {
    const auto cell = std::size_t{1} << level;
    std::vector<std::uint32_t> list;
    const auto add = [&list](const std::array<std::size_t, 6>& corners) {
        std::ranges::transform(corners, std::back_inserter(list),
                               [](std::size_t point) { return static_cast<std::uint32_t>(point); });
    };
    for (std::size_t z = 0; z + cell < kPointsPerSide; z += cell) {
        for (std::size_t x = 0; x + cell < kPointsPerSide; x += cell) {
            const auto corner = grid_point({x, z});
            const auto far_left = grid_point({x, z + cell});
            add({corner, far_left, corner + cell, corner + cell, far_left, far_left + cell});
        }
    }
    for (std::size_t point = kGridPoints; point < kPoints; point += kPointsPerSide) {
        for (std::size_t along = 0; along + cell < kPointsPerSide; along += cell) {
            const auto low = point + along;
            const auto high = grid_point(place_of(low));
            const auto next_high = grid_point(place_of(low + cell));
            add({high, low, next_high, next_high, low, low + cell});
        }
    }
    return list;
}

}  // namespace vw::client
