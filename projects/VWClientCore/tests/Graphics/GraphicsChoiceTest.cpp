#include <VWClientCore/Graphics/GraphicsChoice.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

/// These are the numbers that the headset drew with before there was a choice.
TEST(GraphicsChoiceTest, TheUsualChoiceChangesNothing) {
    constexpr GraphicsChoice kUsual;
    EXPECT_EQ(kUsual.person_picture(), 1024);
    EXPECT_EQ(kUsual.ground_points(), 64);
    EXPECT_FLOAT_EQ(kUsual.ground_blur(), 1.0F);
    EXPECT_EQ(kUsual.ground_reads(), 4);
    EXPECT_TRUE(kUsual.has_shadows());
    EXPECT_FLOAT_EQ(kUsual.nearness(), 1.0F);
    EXPECT_EQ(kUsual.close_up_people(), 2U);
}

TEST(GraphicsChoiceTest, AStepChangesOnlyItsKind) {
    const auto choice = GraphicsChoice{}.with(GraphicsKind::Ground, GraphicsStep::Low);
    EXPECT_EQ(choice.step(GraphicsKind::Ground), GraphicsStep::Low);
    EXPECT_EQ(choice.with(GraphicsKind::Ground, GraphicsStep::Usual), GraphicsChoice{});
}

TEST(GraphicsChoiceTest, NoKindIsFinerThanItsFinest) {
    const auto choice = GraphicsChoice{}.with(GraphicsKind::Water, GraphicsStep::Highest);
    EXPECT_EQ(choice.step(GraphicsKind::Water), GraphicsStep::High);
}

TEST(GraphicsChoiceTest, GoingLowerBeginsWithWhatIsFinerThanUsual) {
    const auto choice = GraphicsChoice{}
                            .with(GraphicsKind::Sharpness, GraphicsStep::Highest)
                            .with(GraphicsKind::Sky, GraphicsStep::Low);
    const auto lower = choice.one_step_lower({});
    EXPECT_EQ(lower, choice.with(GraphicsKind::Sharpness, GraphicsStep::High));
    const auto usual = lower.one_step_lower({});
    EXPECT_EQ(usual.step(GraphicsKind::Ground), GraphicsStep::Usual);
    const auto low = usual.one_step_lower({});
    EXPECT_EQ(low.step(GraphicsKind::Ground), GraphicsStep::Low);
    EXPECT_EQ(low.step(GraphicsKind::Sky), GraphicsStep::Low);
    EXPECT_EQ(low.one_step_lower({}), low);
}

TEST(GraphicsChoiceTest, AMacShowsTheLargestPicturesOfPeople) {
    EXPECT_EQ(GraphicsChoice::for_mac().person_picture(), 2048);
}

}  // namespace
}  // namespace vw::client
