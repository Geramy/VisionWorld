#include <VWClientCore/View/PlateCover.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

const wire::Vec3 kEye{0, 1.6F, 0};

/// A button 2 m ahead with a radius of 0.1 m.
PlateCover one_button() {
    PlateCover cover;
    cover.add({.centre = {0, 1.6F, -2}, .right = {0.1F, 0, 0}, .up = {0, 0.1F, 0}});
    return cover;
}

/// Twice as far away as the button, so it looks half as large and half as far aside.
PlateCover::Plate plate_at(float x, float y, float z = -4) {
    return {.centre = {x, y, z}, .right = {0.4F, 0, 0}, .up = {0, 0.05F, 0}};
}

TEST(PlateCoverTest, PlatesShowWhereNothingHangs) {
    EXPECT_FLOAT_EQ(PlateCover{}.left_of(plate_at(0, 1.6F), kEye), 1.0F);
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(2, 1.6F), kEye), 1.0F);
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(0, 2.2F), kEye), 1.0F);
}

TEST(PlateCoverTest, APlateBehindAButtonIsGone) {
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(0, 1.6F), kEye), 0.0F);
}

TEST(PlateCoverTest, OneEndBehindTheButtonIsEnough) {
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(0.5F, 1.6F), kEye), 0.0F);
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(-0.5F, 1.6F), kEye), 0.0F);
}

TEST(PlateCoverTest, FadesOnTheWayThere) {
    // Its left end is 0.16 m from the middle of the button, so 0.06 m from the rim.
    EXPECT_NEAR(one_button().left_of(plate_at(0.72F, 1.6F), kEye), 0.5F, 1e-3F);
}

TEST(PlateCoverTest, TheNearestThingCounts) {
    auto cover = one_button();
    cover.add({.centre = {1, 1.6F, -2}, .right = {0.1F, 0, 0}, .up = {0, 0.1F, 0}});
    EXPECT_FLOAT_EQ(cover.left_of(plate_at(2, 1.6F), kEye), 0.0F);
    cover.clear();
    EXPECT_FLOAT_EQ(cover.left_of(plate_at(2, 1.6F), kEye), 1.0F);
}

TEST(PlateCoverTest, AHeadHeldAslantChangesNothing) {
    PlateCover cover;
    cover.add({.centre = {0, 1.6F, -2}, .right = {0.08F, 0.06F, 0}, .up = {-0.06F, 0.08F, 0}});
    EXPECT_NEAR(cover.left_of(plate_at(0.72F, 1.6F), kEye), 0.5F, 1e-3F);
}

/// A text 2 m ahead, 0.8 m wide and 0.2 m high.
PlateCover one_text(float opacity = 1.0F) {
    PlateCover cover;
    cover.add({.centre = {0, 1.6F, -2}, .right = {0.4F, 0, 0}, .up = {0, 0.1F, 0}}, opacity);
    return cover;
}

TEST(PlateCoverTest, APlateBehindATextIsGone) {
    EXPECT_FLOAT_EQ(one_text().left_of(plate_at(0, 1.6F), kEye), 0.0F);
    EXPECT_FLOAT_EQ(one_text().left_of(plate_at(1.1F, 1.6F), kEye), 0.0F) << "one end of it";
    EXPECT_FLOAT_EQ(one_text().left_of(plate_at(1.5F, 1.6F), kEye), 1.0F);
    // Its lower edge is 0.06 m above the text.
    EXPECT_NEAR(one_text().left_of(plate_at(0, 1.97F), kEye), 0.5F, 1e-3F);
}

TEST(PlateCoverTest, ComesBackWhileTheTextFades) {
    EXPECT_NEAR(one_text(0.25F).left_of(plate_at(0, 1.6F), kEye), 0.75F, 1e-3F);
}

TEST(PlateCoverTest, ATextCoversNothingBesideOrBeforeIt) {
    EXPECT_FLOAT_EQ(one_text().left_of(plate_at(0, 1.5F, -2), kEye), 1.0F) << "the speaker's name";
    EXPECT_FLOAT_EQ(one_text().left_of(plate_at(0, 1.6F, -1), kEye), 1.0F);
}

TEST(PlateCoverTest, PlatesBehindThePlayerAreNotCovered) {
    EXPECT_FLOAT_EQ(one_button().left_of(plate_at(0, 1.6F, 4), kEye), 1.0F);
}

}  // namespace
}  // namespace vw::client
