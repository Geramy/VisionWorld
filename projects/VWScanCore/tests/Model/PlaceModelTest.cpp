#include <VWScanCore/Model/PlaceModel.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::scan {
namespace {

using avatar::Vector3;

void expect_near(const Vector3& a, const Vector3& b) {
    EXPECT_NEAR(a.x, b.x, 1e-5F);
    EXPECT_NEAR(a.y, b.y, 1e-5F);
    EXPECT_NEAR(a.z, b.z, 1e-5F);
}

ModelLevel stick_along_x() {
    ModelLevel level;
    level.points = {{3.0F, 1.0F, 1.0F}, {5.0F, 1.0F, 1.0F}};
    level.normals = {{1.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}};
    return level;
}

TEST(PlaceModelTest, StandsItUprightOnTheOriginInRealSize) {
    std::array levels{stick_along_x(), stick_along_x()};
    place_model(levels, 0.5F, {1.0F, 0.0F, 0.0F});
    for (const ModelLevel& level : levels) {
        expect_near(level.points[0], {0.0F, 0.0F, 0.0F});
        expect_near(level.points[1], {0.0F, 1.0F, 0.0F});
        expect_near(level.normals[0], {0.0F, 1.0F, 0.0F});
    }
}

TEST(PlaceModelTest, TurnsOverWhatStandsOnItsHead) {
    ModelLevel level;
    level.points = {{0.0F, 2.0F, 0.0F}, {0.0F, -1.0F, 0.0F}};
    level.normals = {{0.0F, 1.0F, 0.0F}, {0.0F, -1.0F, 0.0F}};
    place_model({&level, 1}, 1.0F, {0.0F, -1.0F, 0.0F});
    expect_near(level.points[0], {0.0F, 0.0F, 0.0F});
    expect_near(level.points[1], {0.0F, 3.0F, 0.0F});
}

}  // namespace
}  // namespace vw::scan
