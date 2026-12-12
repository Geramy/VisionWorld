#include <VWClientCore/Land/LandMesh.hpp>

#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <memory>

namespace vw::client {
namespace {

constexpr auto kSide = static_cast<std::int64_t>(LandMesh::kPointsPerSide);
constexpr auto kLast = kSide - 1;

/// A chunk with the four around it, as far as they are known.
class Surroundings {
public:
    Surroundings(const TerrainChunk& chunk, const TerrainMap& land)
        : chunk_(chunk),
          west_(land.find({chunk.id().x - 1, chunk.id().z})),
          east_(land.find({chunk.id().x + 1, chunk.id().z})),
          north_(land.find({chunk.id().x, chunk.id().z - 1})),
          south_(land.find({chunk.id().x, chunk.id().z + 1})) {}

    /// Over four metres, because heights are whole centimetres and shorter slopes
    /// would show the steps.
    [[nodiscard]] float rise_x(std::int64_t x, std::int64_t z) const {
        const auto from = west_ ? x - kReach : std::max(x - kReach, std::int64_t{0});
        const auto to = east_ ? x + kReach : std::min(x + kReach, kLast);
        return (height(to, z) - height(from, z)) / static_cast<float>(to - from);
    }
    [[nodiscard]] float rise_z(std::int64_t x, std::int64_t z) const {
        const auto from = north_ ? z - kReach : std::max(z - kReach, std::int64_t{0});
        const auto to = south_ ? z + kReach : std::min(z + kReach, kLast);
        return (height(x, to) - height(x, from)) / static_cast<float>(to - from);
    }

private:
    static constexpr std::int64_t kReach = 2;

    static float sample(const TerrainChunk& chunk, std::int64_t x, std::int64_t z) {
        return chunk.sample(static_cast<std::size_t>(x), static_cast<std::size_t>(z));
    }

    [[nodiscard]] float height(std::int64_t x, std::int64_t z) const {
        if (x < 0) {
            return sample(*west_, x + kLast, z);
        }
        if (x > kLast) {
            return sample(*east_, x - kLast, z);
        }
        if (z < 0) {
            return sample(*north_, x, z + kLast);
        }
        return z > kLast ? sample(*south_, x, z - kLast) : sample(chunk_, x, z);
    }

    const TerrainChunk& chunk_;
    std::shared_ptr<const TerrainChunk> west_;
    std::shared_ptr<const TerrainChunk> east_;
    std::shared_ptr<const TerrainChunk> north_;
    std::shared_ptr<const TerrainChunk> south_;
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
