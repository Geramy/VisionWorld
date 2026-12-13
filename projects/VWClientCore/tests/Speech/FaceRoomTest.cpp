#include <VWClientCore/Speech/FaceRoom.hpp>

#include <gtest/gtest.h>

#include <array>

namespace vw::client {
namespace {

constexpr float kHalfWidth = 0.4F;
constexpr float kHeight = 0.2F;
constexpr float kMost = 0.5F;

auto lift(std::span<const FaceRoom::Face> faces) {
    return FaceRoom::lift(kHalfWidth, kHeight, faces, kMost);
}

TEST(FaceRoomTest, StaysWhereNoFaceIsBehind) {
    const std::array faces{FaceRoom::Face{0.0F, -0.1F, 0.05F}, FaceRoom::Face{0.6F, 0.1F, 0.1F},
                           FaceRoom::Face{0.0F, 0.4F, 0.1F}};
    EXPECT_EQ(lift(faces), 0.0F);
}

TEST(FaceRoomTest, RisesAboveAFace) {
    const std::array faces{FaceRoom::Face{0.2F, 0.1F, 0.05F}};
    EXPECT_FLOAT_EQ(lift(faces).value(), 0.15F);
}

TEST(FaceRoomTest, DoesNotCoverAnotherFaceFurtherUp) {
    const std::array faces{FaceRoom::Face{0.0F, 0.3F, 0.05F}, FaceRoom::Face{0.2F, 0.1F, 0.05F}};
    EXPECT_FLOAT_EQ(lift(faces).value(), 0.35F);
}

TEST(FaceRoomTest, GivesUpRatherThanFlyAway) {
    const std::array faces{FaceRoom::Face{0.0F, 0.1F, 0.1F}, FaceRoom::Face{0.0F, 0.3F, 0.1F},
                           FaceRoom::Face{0.0F, 0.5F, 0.1F}};
    EXPECT_FALSE(lift(faces));
}

}  // namespace
}  // namespace vw::client
