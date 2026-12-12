#include <VWShared/Avatar/Skeleton.hpp>

#include <gtest/gtest.h>

#include <set>
#include <string>

namespace vw::avatar {
namespace {

static_assert(Skeleton::kPoints.find("head_top") == BodyPoint::HeadTop);
static_assert(Skeleton::kPoints[BodyPoint::HeadTop].parent == Bone::Head);

template <typename Table>
void expect_names_lead_back(const Table& table) {
    std::set<std::string_view> names;
    for (std::size_t index = 0; index < table.size(); ++index) {
        const auto id = table.id_at(index);
        EXPECT_EQ(table.find(table.name_of(id)), id);
        EXPECT_TRUE(names.insert(table.name_of(id)).second) << table.name_of(id);
    }
    EXPECT_FALSE(table.find("").has_value());
    EXPECT_FALSE(table.find("tail").has_value());
}

TEST(SkeletonTest, FindsEverythingByItsName) {
    expect_names_lead_back(Skeleton::kBones);
    expect_names_lead_back(Skeleton::kParts);
    expect_names_lead_back(Skeleton::kFaceShapes);
    expect_names_lead_back(Skeleton::kPoints);
    expect_names_lead_back(Skeleton::kSliders);
    expect_names_lead_back(Skeleton::kSlots);
    EXPECT_FALSE(Skeleton::kPoints.find("Head_Top").has_value());
}

TEST(SkeletonTest, HasTheFaceShapesAndJointsOfTheHeadset) {
    EXPECT_EQ(Skeleton::kFaceShapes.size(), 52U);
    EXPECT_EQ(Skeleton::kBones.size(), 65U);
}

TEST(SkeletonTest, ParentsComeFirst) {
    EXPECT_FALSE(Skeleton::kBones[Bone::Hips].parent.has_value());
    for (std::size_t index = 1; index < Skeleton::kBones.size(); ++index) {
        const auto& bone = Skeleton::kBones[Skeleton::kBones.id_at(index)];
        ASSERT_TRUE(bone.parent.has_value()) << bone.name;
        EXPECT_LT(static_cast<std::size_t>(*bone.parent), index) << bone.name;
    }
}

std::string on_the_other_side(std::string name) {
    if (name.starts_with("left")) {
        return "right" + name.substr(4);
    }
    return name.starts_with("right") ? "left" + name.substr(5) : name;
}

Vector3 mirrored(const Vector3& v) { return {-v.x, v.y, v.z}; }

TEST(SkeletonTest, LeftAndRightMirrorEachOther) {
    for (const auto& bone : Skeleton::kBones) {
        const auto other = Skeleton::kBones.find(on_the_other_side(std::string{bone.name}));
        ASSERT_TRUE(other.has_value()) << bone.name;
        EXPECT_EQ(Skeleton::kBones[*other].position, mirrored(bone.position)) << bone.name;
    }
    for (const auto& point : Skeleton::kPoints) {
        const auto other = Skeleton::kPoints.find(on_the_other_side(std::string{point.name}));
        ASSERT_TRUE(other.has_value()) << point.name;
        EXPECT_EQ(Skeleton::kPoints[*other].position, mirrored(point.position)) << point.name;
        EXPECT_EQ(Skeleton::kPoints[*other].forward, mirrored(point.forward)) << point.name;
    }
}

TEST(SkeletonTest, PointsHaveAxesAtRightAngles) {
    const auto dot = [](const Vector3& a, const Vector3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    };
    for (const auto& point : Skeleton::kPoints) {
        EXPECT_NEAR(dot(point.forward, point.forward), 1.0F, 1e-5F) << point.name;
        EXPECT_NEAR(dot(point.up, point.up), 1.0F, 1e-5F) << point.name;
        EXPECT_NEAR(dot(point.forward, point.up), 0.0F, 1e-5F) << point.name;
    }
}

}  // namespace
}  // namespace vw::avatar
