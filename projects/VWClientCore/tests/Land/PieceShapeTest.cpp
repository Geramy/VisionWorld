#include <VWClientCore/Land/PieceShape.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using globe::Vector;

/// A piece that bends down to all sides and has no right angles.
PieceShape bent() {
    auto shape = PieceShape::flat({100.0, -2.0, -50.0}, 800.0);
    shape.column.z = 120.0;
    shape.column_bend = {0.0, -9.0, 1.0};
    shape.row_bend = {0.5, -7.0, 0.0};
    shape.twist = {3.0, 1.0, -4.0};
    shape.up_column = {0.02, 0.0, 0.0};
    shape.up_row = {0.0, 0.0, 0.03};
    return shape;
}

void expect_near(const Vector& a, const Vector& b) {
    EXPECT_LT((a - b).length(), 1.0e-9);
}

TEST(PieceShapeTest, AFlatOneIsASquare) {
    const auto shape = PieceShape::flat({10.0, 1.0, 20.0}, 128.0);
    expect_near(shape.at(0.5, 0.25, 3.0), {74.0, 4.0, 52.0});
    EXPECT_EQ(shape.distance_from({74.0, 50.0, 50.0}), 0.0);
    EXPECT_DOUBLE_EQ(shape.distance_from({7.0, 0.0, 16.0}), 5.0);
    EXPECT_DOUBLE_EQ(shape.distance_from({70.0, 0.0, 150.0}), 2.0);
}

TEST(PieceShapeTest, APartLiesWhereTheWholeDoes) {
    const auto whole = bent();
    const auto part = whole.part(0.25, 0.625, 0.125);
    for (const auto a : {0.0, 0.3, 1.0}) {
        for (const auto b : {0.0, 0.7, 1.0}) {
            expect_near(part.at(a, b, 40.0), whole.at(0.25 + 0.125 * a, 0.625 + 0.125 * b, 40.0));
        }
    }
}

TEST(PieceShapeTest, TheBoxHoldsEveryPoint) {
    const auto shape = bent();
    const auto [low, high] = shape.box(-30.0, 500.0);
    for (auto a = 0.0; a <= 1.0; a += 0.0625) {
        for (auto b = 0.0; b <= 1.0; b += 0.0625) {
            for (const auto height : {-30.0, 0.0, 500.0}) {
                const auto point = shape.at(a, b, height);
                EXPECT_TRUE(point.x >= low.x && point.y >= low.y && point.z >= low.z);
                EXPECT_TRUE(point.x <= high.x && point.y <= high.y && point.z <= high.z);
            }
        }
    }
}

}  // namespace
}  // namespace vw::client
