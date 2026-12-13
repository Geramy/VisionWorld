#include <VWScanCore/Model/StandModel.hpp>

#include <gtest/gtest.h>

namespace vw::scan {
namespace {

TEST(StandModelTest, StandsItUpAndGivesItItsSize) {
    Model model;
    auto& level = model.levels.emplace_back();
    level.points = {{1, 2, 3}};
    level.normals = {{0, 0, 1}};
    const auto lying = standing(model, 2.0F, false);
    EXPECT_EQ(lying.levels[0].points[0], (avatar::Vector3{2, 4, 6}));
    EXPECT_EQ(lying.levels[0].normals[0], (avatar::Vector3{0, 0, 1}));
    const auto stood = standing(model, 2.0F, true);
    EXPECT_EQ(stood.levels[0].points[0], (avatar::Vector3{2, 6, -4}));
    EXPECT_EQ(stood.levels[0].normals[0], (avatar::Vector3{0, 1, 0}));
}

}  // namespace
}  // namespace vw::scan
