#include <VWScanCore/Guidance/PictureMoment.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::scan {
namespace {

using avatar::Vector3;

constexpr double kFrame = 1.0 / 60.0;

/// Walks round a thing one metre away and counts the pictures.
int pictures_on_a_walk(float metres_per_second, float part_of_circle) {
    PictureMoment moment{{0.0F, 0.0F, 0.0F}};
    int pictures = 0;
    const double end = static_cast<double>(part_of_circle * 6.2831853F / metres_per_second);
    for (double seconds = 0.0; seconds < end; seconds += kFrame) {
        const float turn = static_cast<float>(seconds) * metres_per_second;
        const PictureMoment::Camera camera{.seconds = seconds,
                                           .position = {std::cos(turn), 0.0F, std::sin(turn)},
                                           .turn = {0.0F, -std::sin(turn / 2.0F), 0.0F, std::cos(turn / 2.0F)}};
        if (moment.is_now(camera)) {
            moment.picture_taken(camera);
            ++pictures;
        }
    }
    return pictures;
}

TEST(PictureMomentTest, TakesPicturesByTheWayAndNotByTheTime) {
    EXPECT_NEAR(pictures_on_a_walk(0.1F, 1.0F), 30, 2);
    EXPECT_NEAR(pictures_on_a_walk(0.3F, 1.0F), 30, 2);
    EXPECT_NEAR(pictures_on_a_walk(0.2F, 0.5F), 15, 2);
}

TEST(PictureMomentTest, WaitsWhileTheCameraIsTooFast) {
    EXPECT_EQ(pictures_on_a_walk(0.8F, 1.0F), 0);
}

TEST(PictureMomentTest, TakesOnlyOneFromTheSamePlace) {
    PictureMoment moment{{0.0F, 0.0F, 0.0F}};
    int pictures = 0;
    for (int frame = 0; frame < 600; ++frame) {
        const PictureMoment::Camera camera{.seconds = frame * kFrame, .position = {1.0F, 0.0F, 0.0F}, .turn = {}};
        if (moment.is_now(camera)) {
            moment.picture_taken(camera);
            ++pictures;
        }
    }
    EXPECT_EQ(pictures, 1);
}

TEST(PictureMomentTest, DoesNotTakeAJumpOfThePlaceForAMovement) {
    PictureMoment moment{{0.0F, 0.0F, 0.0F}};
    EXPECT_FALSE(moment.is_now({.seconds = 0.0, .position = {1.0F, 0.0F, 0.0F}, .turn = {}}));
    moment.lose_place();
    EXPECT_FALSE(moment.is_now({.seconds = 0.1, .position = {5.0F, 0.0F, 0.0F}, .turn = {}}));
    EXPECT_FALSE(moment.is_too_fast());
}

}  // namespace
}  // namespace vw::scan
