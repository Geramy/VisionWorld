#include <VWClientCore/Options/OptionBoard.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using Side = OptionBoard::Side;

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr HeadPose kHead{.x = 0.2F, .y = 1.6F, .z = 0.1F};

Ray looking(float yaw_degrees, float pitch_degrees) {
    const auto yaw = yaw_degrees * kDegree;
    const auto pitch = pitch_degrees * kDegree;
    return {{kHead.x, kHead.y, kHead.z},
            {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}};
}

Ray looking_at(const wire::Vec3& place) {
    const wire::Vec3 to{place.x() - kHead.x, place.y() - kHead.y, place.z() - kHead.z};
    const auto metres = std::sqrt(to.x() * to.x() + to.y() * to.y() + to.z() * to.z());
    return {{kHead.x, kHead.y, kHead.z}, {to.x() / metres, to.y() / metres, to.z() / metres}};
}

wire::Vec3 moved(const Panel& panel, float right, float up) {
    return {panel.centre.x() + panel.right.x() * right + panel.up.x() * up,
            panel.centre.y() + panel.right.y() * right + panel.up.y() * up,
            panel.centre.z() + panel.right.z() * right + panel.up.z() * up};
}

float yaw_of(const wire::Vec3& place) {
    return std::atan2(kHead.x - place.x(), kHead.z - place.z()) / kDegree;
}

TEST(OptionBoardTest, HangsBesideTheThing) {
    for (const auto yaw : {-60.0F, 0.0F, 60.0F}) {
        const OptionBoard on_right{looking(yaw, -10), 40.0F, 0.0F, Side::Right, {4}};
        EXPECT_NEAR(yaw_of(moved(on_right.panel(), -1, 0)) - yaw, -3.0F, 0.5F);
        const OptionBoard on_left{looking(yaw, -10), 40.0F, 0.0F, Side::Left, {4}};
        EXPECT_NEAR(yaw_of(moved(on_left.panel(), 1, 0)) - yaw, 3.0F, 0.5F);
        EXPECT_FALSE(on_left.row_at(looking(yaw, -10)));
    }
}

TEST(OptionBoardTest, LeavesAWideThingFree) {
    const OptionBoard board{looking(0, 0), 4.0F, 0.35F, Side::Right, {4}};
    EXPECT_NEAR(yaw_of(moved(board.panel(), -1, 0)), -3.0F - std::atan2(0.35F, 4.0F) / kDegree, 0.5F);
}

TEST(OptionBoardTest, LooksEquallyLargeNearAndFar) {
    const auto width = [](float metres_away) {
        const OptionBoard board{looking(0, 0), metres_away, 0.0F, Side::Right, {3}};
        return yaw_of(moved(board.panel(), -1, 0)) - yaw_of(moved(board.panel(), 1, 0));
    };
    EXPECT_NEAR(width(0.3F), width(500.0F), 0.1F);
    EXPECT_NEAR(width(1.2F), width(500.0F), 0.1F);
}

TEST(OptionBoardTest, KnowsTheRowThatSomeoneLooksAt) {
    for (const auto pitch : {-70.0F, -20.0F, 30.0F}) {
        const OptionBoard board{looking(20, pitch), 2.0F, 0.0F, Side::Right, {5}};
        for (std::size_t row = 0; row < 5; ++row) {
            for (const auto side : {-0.95F, 0.0F, 0.95F}) {
                const auto place = moved(board.row(row), side, side);
                EXPECT_EQ(board.row_at(looking_at(place)), row) << pitch << ' ' << side;
            }
        }
        EXPECT_FALSE(board.row_at(looking_at(moved(board.panel(), 0, 0.95F)))) << "the title";
        EXPECT_FALSE(board.row_at(looking_at(moved(board.panel(), 1.3F, 0))));
        EXPECT_FALSE(board.row_at(looking_at(moved(board.panel(), 0, -1.3F))));
    }
}

TEST(OptionBoardTest, KeepsTheRowsBelowANote) {
    const OptionLook with_note{.rows = 2, .has_note = true};
    const OptionBoard board{looking(0, 0), 2.0F, 0.0F, Side::Right, with_note};
    for (std::size_t row = 0; row < 2; ++row) {
        EXPECT_EQ(board.row_at(looking_at(board.row(row).centre)), row);
    }
    const auto points = OptionLook::kTitle + OptionLook::kGap + OptionLook::kNote / 2;
    const auto up = 1.0F - points / (with_note.height() / 2);
    EXPECT_FALSE(board.row_at(looking_at(moved(board.panel(), 0, up)))) << "the note";
}

TEST(OptionBoardTest, KnowsNoRowBehindThePlayer) {
    const OptionBoard board{looking(0, 0), 2.0F, 0.0F, Side::Right, {2}};
    auto look = looking_at(board.row(0).centre);
    look.direction = {-look.direction.x(), -look.direction.y(), -look.direction.z()};
    EXPECT_FALSE(board.row_at(look));
}

TEST(OptionBoardTest, TitleDragHitsTitleBarWithoutStealingFirstRow) {
    const OptionBoard board{looking(0, 0), 2.0F, 0.0F, Side::Right, {3}};
    const auto title_spot = moved(board.panel(), 0.0F, 0.90F);
    EXPECT_TRUE(board.is_on_title(looking_at(title_spot)));
    const auto row0_top = moved(board.row(0), 0.0F, 0.95F);
    EXPECT_FALSE(board.is_on_title(looking_at(row0_top)));
    EXPECT_EQ(board.row_at(looking_at(row0_top)), 0U);
}

}  // namespace
}  // namespace vw::client
