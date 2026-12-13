#include <VWScanCore/Size/PlaceInRoom.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <random>
#include <vector>

namespace vw::scan {
namespace {

using avatar::Rotation;
using avatar::Vector3;

constexpr Rotation kTurn{0.18257419F, 0.36514837F, 0.5477226F, 0.73029674F};
constexpr Vector3 kPosition{1.0F, -2.0F, 0.5F};
constexpr float kScale = 0.4F;

std::vector<KnownCamera> walk_round(float noise, int count = 40) {
    std::mt19937 random{7};
    std::normal_distribution<float> shake{0.0F, noise > 0.0F ? noise : 1.0F};
    std::vector<KnownCamera> cameras;
    for (int i = 0; i < count; ++i) {
        const float turn = 0.5F * static_cast<float>(i);
        const Vector3 in_model{3.0F * std::cos(turn), static_cast<float>(i % 3), 3.0F * std::sin(turn)};
        Vector3 in_room = kTurn.turn(in_model) * kScale + kPosition;
        if (noise > 0.0F) {
            in_room = in_room + Vector3{shake(random), shake(random), shake(random)};
        }
        cameras.push_back({in_model, in_room});
    }
    return cameras;
}

void expect_truth(const std::optional<PlaceInRoom>& place, float tolerance) {
    ASSERT_TRUE(place);
    EXPECT_NEAR(place->metres_per_unit, kScale, kScale * tolerance);
    const Vector3 gap = place->to_room({1.0F, 2.0F, 3.0F}) - (kTurn.turn({1.0F, 2.0F, 3.0F}) * kScale + kPosition);
    EXPECT_LT(std::hypot(gap.x, gap.y, gap.z), tolerance);
}

TEST(PlaceInRoomTest, FindsSizeTurnAndPlace) {
    expect_truth(find_place(walk_round(0.0F)), 1e-3F);
    expect_truth(find_place(walk_round(0.01F)), 0.02F);
}

TEST(PlaceInRoomTest, LeavesOutCamerasThatWereFoundInTheWrongPlace) {
    auto cameras = walk_round(0.005F);
    for (std::size_t i = 0; i < 8; ++i) {
        cameras[i * 4].in_model = {20.0F, static_cast<float>(i), -7.0F};
    }
    expect_truth(find_place(cameras), 0.02F);
}

TEST(PlaceInRoomTest, KnowsTheWayUp) {
    const auto place = find_place(walk_round(0.0F));
    ASSERT_TRUE(place);
    const Vector3 up = kTurn.turn(place->up_in_model());
    EXPECT_NEAR(up.y, 1.0F, 1e-4F);
}

TEST(PlaceInRoomTest, SaysNothingWhenItCannotKnow) {
    EXPECT_FALSE(find_place({}));
    EXPECT_FALSE(find_place(walk_round(0.0F, 5)));
    EXPECT_FALSE(find_place(std::vector<KnownCamera>(10)));
    auto mixed_up = walk_round(0.0F);
    for (std::size_t i = 0; i < mixed_up.size(); ++i) {
        mixed_up[i].in_room = walk_round(0.0F)[(i * 17 + 5) % mixed_up.size()].in_room;
    }
    EXPECT_FALSE(find_place(mixed_up));
}

}  // namespace
}  // namespace vw::scan
