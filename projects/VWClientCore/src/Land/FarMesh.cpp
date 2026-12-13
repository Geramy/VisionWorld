#include <VWClientCore/Land/FarMesh.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kSide = FarMesh::kPointsPerSide;

/// Metres it climbs for each metre at point `i` of a line of them. At the ends it follows
/// the curve, so that the light changes evenly from tile to tile without knowing the other.
template <typename Height>
float rise(const Height& height, std::size_t i, float step) {
    if (i == 0) {
        return (-3.0F * height(0) + 4.0F * height(1) - height(2)) / (2.0F * step);
    }
    if (i == kSide - 1) {
        return (3.0F * height(i) - 4.0F * height(i - 1) + height(i - 2)) / (2.0F * step);
    }
    return (height(i + 1) - height(i - 1)) / (2.0F * step);
}

std::uint16_t number(std::size_t x, std::size_t z) {
    return static_cast<std::uint16_t>(z * kSide + x);
}

class BlockList {
public:
    explicit BlockList(std::size_t cell) : cell_(cell) {}

    void add_ground(std::size_t left, std::size_t top) {
        for (auto z = top; z < top + FarMesh::kCellsPerBlock; z += cell_) {
            for (auto x = left; x < left + FarMesh::kCellsPerBlock; x += cell_) {
                const auto east = number(x + cell_, z);
                const auto south = number(x, z + cell_);
                add({number(x, z), south, east, east, south, number(x + cell_, z + cell_)});
            }
        }
    }

    void add_skirts(std::size_t left, std::size_t top) {
        constexpr auto kSize = FarMesh::kCellsPerBlock;
        for (std::size_t i = 0; i < kSize; i += cell_) {
            const auto next = i + cell_;
            hang(number(left + i, top), number(left + next, top));
            hang(number(left + i, top + kSize), number(left + next, top + kSize));
            hang(number(left, top + i), number(left, top + next));
            hang(number(left + kSize, top + i), number(left + kSize, top + next));
        }
    }

    [[nodiscard]] std::vector<std::uint16_t> take() { return std::move(list_); }

private:
    void add(const std::array<std::uint16_t, 6>& corners) {
        list_.insert(list_.end(), corners.begin(), corners.end());
    }
    void hang(std::uint16_t from, std::uint16_t to) {
        const auto low = [](std::uint16_t point) {
            return static_cast<std::uint16_t>(point | FarMesh::kHangs);
        };
        add({from, low(from), to, to, low(from), low(to)});
    }

    std::size_t cell_;
    std::vector<std::uint16_t> list_;
};

}  // namespace

std::vector<LandVertex> FarMesh::points(const OverviewTile& tile) {
    const auto step = static_cast<float>(tile.id().cell_metres());
    std::vector<LandVertex> points;
    points.reserve(kSide * kSide);
    for (std::size_t z = 0; z < kSide; ++z) {
        for (std::size_t x = 0; x < kSide; ++x) {
            points.push_back({tile.sample(x, z),
                              rise([&](std::size_t i) { return tile.sample(i, z); }, x, step),
                              rise([&](std::size_t i) { return tile.sample(x, i); }, z, step)});
        }
    }
    return points;
}

std::array<FarMesh::Reach, FarMesh::kBlocks> FarMesh::reaches(const OverviewTile& tile) {
    std::array<Reach, kBlocks> reaches{};
    for (std::size_t block = 0; block < kBlocks; ++block) {
        const auto left = block % kBlocksPerSide * kCellsPerBlock;
        const auto top = block / kBlocksPerSide * kCellsPerBlock;
        auto& [lowest, highest] = reaches[block];
        lowest = highest = tile.sample(left, top);
        for (auto z = top; z <= top + kCellsPerBlock; ++z) {
            for (auto x = left; x <= left + kCellsPerBlock; ++x) {
                lowest = std::min(lowest, tile.sample(x, z));
                highest = std::max(highest, tile.sample(x, z));
            }
        }
    }
    return reaches;
}

std::vector<std::uint16_t> FarMesh::triangles(std::size_t cell) {
    static_assert(kPointsPerSide * kPointsPerSide <= kHangs);
    BlockList list{cell};
    for (std::size_t block = 0; block < kBlocks; ++block) {
        const auto left = block % kBlocksPerSide * kCellsPerBlock;
        const auto top = block / kBlocksPerSide * kCellsPerBlock;
        list.add_ground(left, top);
        list.add_skirts(left, top);
    }
    return list.take();
}

}  // namespace vw::client
