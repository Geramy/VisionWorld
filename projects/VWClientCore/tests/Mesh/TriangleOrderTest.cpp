#include <VWClientCore/Mesh/TriangleOrder.hpp>

#include <gtest/gtest.h>

#include <array>
#include <random>

namespace vw::client {
namespace {

using Triangle = std::array<std::uint32_t, 3>;

constexpr std::uint32_t kSide = 40;

/// A square net of 2 * kSide * kSide triangles.
std::vector<Triangle> net() {
    std::vector<Triangle> triangles;
    for (std::uint32_t y = 0; y < kSide; ++y) {
        for (std::uint32_t x = 0; x < kSide; ++x) {
            const auto corner = y * (kSide + 1) + x;
            const auto below = corner + kSide + 1;
            triangles.push_back({corner, below, corner + 1});
            triangles.push_back({corner + 1, below, below + 1});
        }
    }
    return triangles;
}

template <typename Index = std::uint32_t>
std::vector<Index> corners_of(const std::vector<Triangle>& triangles) {
    std::vector<Index> corners;
    for (const auto& triangle : triangles) {
        corners.insert(corners.end(), triangle.begin(), triangle.end());
    }
    return corners;
}

/// Sorted, each beginning with its smallest corner, but seen from the same side.
template <typename Index>
std::vector<Triangle> triangles_of(const std::vector<Index>& corners) {
    std::vector<Triangle> triangles;
    for (std::size_t i = 0; i < corners.size(); i += 3) {
        Triangle triangle{corners[i], corners[i + 1], corners[i + 2]};
        std::ranges::rotate(triangle, std::ranges::min_element(triangle));
        triangles.push_back(triangle);
    }
    std::ranges::sort(triangles);
    return triangles;
}

TEST(TriangleOrderTest, WorksOutPointsHardlyMoreThanOnce) {
    auto triangles = net();
    std::ranges::shuffle(triangles, std::mt19937{3});
    auto corners = corners_of(triangles);
    EXPECT_GT(TriangleOrder::worked_out(corners), 2 * triangles.size());
    TriangleOrder::improve(std::span{corners});
    // Half a point for each triangle would be the best that any order can do.
    EXPECT_LT(TriangleOrder::worked_out(corners), triangles.size() * 7 / 10);
}

TEST(TriangleOrderTest, KeepsEveryTriangleAndItsSide) {
    auto triangles = net();
    std::ranges::shuffle(triangles, std::mt19937{5});
    auto corners = corners_of<std::uint16_t>(triangles);
    const auto before = triangles_of(corners);
    TriangleOrder::improve(std::span{corners});
    EXPECT_EQ(triangles_of(corners), before);
}

TEST(TriangleOrderTest, TakesDamagedAndLonelyTriangles) {
    std::vector<std::uint32_t> corners{7, 7, 7, 0, 1, 1, 90, 91, 92, 0, 1, 2, 7, 7, 7};
    const auto before = triangles_of(corners);
    TriangleOrder::improve(std::span{corners});
    EXPECT_EQ(triangles_of(corners), before);
    std::vector<std::uint32_t> nothing;
    TriangleOrder::improve(std::span{nothing});
    EXPECT_TRUE(nothing.empty());
}

TEST(TriangleOrderTest, LeavesAnOrderThatIsAlreadyGood) {
    auto corners = corners_of(net());
    TriangleOrder::improve(std::span{corners});
    const auto good = corners;
    TriangleOrder::improve(std::span{corners});
    EXPECT_LE(TriangleOrder::worked_out(corners), TriangleOrder::worked_out(good));
}

TEST(TriangleOrderTest, CountsWhatIsForgotten) {
    EXPECT_EQ(TriangleOrder::worked_out(std::array<std::uint32_t, 6>{0, 1, 2, 2, 1, 3}), 4U);
    std::vector<std::uint32_t> far_apart{0, 0, 0};
    for (std::uint32_t i = 1; i <= TriangleOrder::kRemembered; ++i) {
        far_apart.push_back(i);
    }
    far_apart.push_back(0);
    EXPECT_EQ(TriangleOrder::worked_out(far_apart), TriangleOrder::kRemembered + 2);
}

}  // namespace
}  // namespace vw::client
