#include <VWPairing/Place/CommonPlace.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

namespace vw::pairing {
namespace {

avatar::Rotation turned(float x, float y, float z, float radians) {
    const auto s = std::sin(radians / 2);
    return {x * s, y * s, z * s, std::cos(radians / 2)};
}

/// The phone's room as it lies in the glasses' room.
Pose rooms(float radians) {
    return {{1.5F, -0.2F, 3.0F}, turned(0, 1, 0, radians)};
}

/// A hand that moves the phone about.
std::vector<SharedSight> sights_in(const Pose& glasses_from_phone, std::size_t count) {
    std::vector<SharedSight> sights;
    for (std::size_t i = 0; i < count; ++i) {
        const auto t = static_cast<float>(i);
        const Pose phone{{0.1F * std::sin(t), 1.2F + 0.02F * t, -0.05F * t},
                         turned(0, 1, 0, 0.2F * t) * turned(1, 0, 0, 0.4F)};
        sights.push_back({glasses_from_phone * phone, phone});
    }
    return sights;
}

void expect_near(const avatar::Vector3& a, const avatar::Vector3& b, float metres) {
    EXPECT_NEAR(a.x, b.x, metres);
    EXPECT_NEAR(a.y, b.y, metres);
    EXPECT_NEAR(a.z, b.z, metres);
}

TEST(CommonPlaceTest, FindsTheRoomThatWasUsed) {
    for (const auto radians : {0.0F, 0.7F, -2.5F, 3.1415F, -3.1415F}) {
        const auto truth = rooms(radians);
        const auto found = CommonPlace::find(sights_in(truth, 8));
        ASSERT_TRUE(found) << radians;
        const Pose somewhere{{0.4F, 1.0F, -2.0F}, turned(0, 0, 1, 0.3F)};
        const auto expected = truth * somewhere;
        const auto placed = found->to_glasses(somewhere);
        expect_near(placed.position, expected.position, 0.001F);
        expect_near(placed.to_room({0, 0, 1}), expected.to_room({0, 0, 1}), 0.001F);
        EXPECT_LT(found->spread_metres(), 0.001F);
    }
}

TEST(CommonPlaceTest, OneWrongSightDoesNotCount) {
    const auto truth = rooms(1.0F);
    auto sights = sights_in(truth, 9);
    sights[4].seen_by_glasses.position.x += 2.0F;
    const auto found = CommonPlace::find(sights);
    ASSERT_TRUE(found);
    expect_near(found->to_glasses({}).position, truth.position, 0.001F);
}

TEST(CommonPlaceTest, SaysNothingWhenItCannotKnow) {
    EXPECT_FALSE(CommonPlace::find(sights_in(rooms(0.5F), CommonPlace::kFewestSights - 1)));
    auto sights = sights_in(rooms(0.5F), 8);
    for (std::size_t i = 0; i < sights.size(); ++i) {
        sights[i].seen_by_glasses.position.z += 0.2F * static_cast<float>(i);
    }
    EXPECT_FALSE(CommonPlace::find(sights)) << "they do not agree";
    auto tilted = sights_in(rooms(0.5F), 8);
    for (auto& sight : tilted) {
        sight.seen_by_glasses.turn = turned(1, 0, 0, 0.5F) * sight.seen_by_glasses.turn;
    }
    EXPECT_FALSE(CommonPlace::find(tilted)) << "up is up for both";
}

}  // namespace
}  // namespace vw::pairing
