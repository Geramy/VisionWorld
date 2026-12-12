#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

/// Climbs towards -z, with knolls as high as a step every two metres.
class KnollyGround : public IGround<KnollyGround> {
public:
    KnollyGround(float climb, float knolls) : climb_(climb), knolls_(knolls) {}

private:
    friend IGround<KnollyGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        return {.height = -climb_ * z + knolls_ * std::sin(3.0F * x) * std::sin(3.0F * z)};
    }
    [[nodiscard]] float do_sea_level() const { return -1000.0F; }

    float climb_;
    float knolls_;
};

struct Ride {
    float fastest = 0.0F;
    float hardest = 0.0F;
    float farthest = 0.0F;
};

/// Walks on for ten seconds, after three to get going.
Ride ride(const KnollyGround& ground, float climb) {
    Walker walker{ground};
    const PlayerStance in_room{0.3F, 0.0F, 0.0F};
    Ride ride;
    auto last = 0.0F;
    auto rising = 0.0F;
    for (int frame = 0; frame < 13 * 90; ++frame) {
        walker.step({.forward = 1.0F}, in_room, kFrameSeconds);
        // What is left when the long slope is taken away.
        const auto view = walker.view_height() + climb * walker.room().to_world(in_room).z;
        const auto now = (view - last) / kFrameSeconds;
        if (frame > 3 * 90) {
            ride.fastest = std::max(ride.fastest, std::abs(now));
            ride.hardest = std::max(ride.hardest, std::abs(now - rising) / kFrameSeconds);
            ride.farthest = std::max(ride.farthest, std::abs(view));
        }
        last = view;
        rising = now;
    }
    return ride;
}

TEST(ViewHeightTest, GlidesOverKnolls) {
    const auto over = ride(KnollyGround{0.0F, 0.15F}, 0.0F);
    EXPECT_LT(over.farthest, 0.01F);
    EXPECT_LT(over.fastest, 0.02F);
    EXPECT_LT(over.hardest, 0.1F);
}

TEST(ViewHeightTest, DoesNotFallBehindOnALongSlope) {
    const auto up = ride(KnollyGround{0.5F, 0.0F}, 0.5F);
    EXPECT_LT(up.farthest, 0.02F);
}

TEST(ViewHeightTest, NeverComesCloseToTheGround) {
    ViewHeight view;
    view.put(0.0F);
    for (int frame = 0; frame < 900; ++frame) {
        // A cliff of 6 m goes up in front of them, and they get onto it at once.
        const auto feet = frame < 300 ? 0.0F : 6.0F;
        view.follow(feet, 3.0F, 1.0F, kFrameSeconds);
        EXPECT_GT(view.metres(), feet - 0.45F);
    }
    EXPECT_NEAR(view.metres(), 6.0F, 0.36F);
}

TEST(ViewHeightTest, TheKneesTakeALanding) {
    const KnollyGround flat{0.0F, 0.0F};
    Walker walker{flat};
    const PlayerStance in_room{};
    walker.step({}, in_room, kFrameSeconds);
    WalkInput jump;
    jump.jump.jumps = true;
    walker.step(jump, in_room, kFrameSeconds);
    auto highest = 0.0F;
    auto lowest = 0.0F;
    for (int frame = 0; frame < 3 * 90; ++frame) {
        walker.step({}, in_room, kFrameSeconds);
        highest = std::max(highest, walker.view_height());
        lowest = std::min(lowest, walker.view_height());
    }
    EXPECT_NEAR(highest, JumpArc::height(1.0F), 0.01F);
    EXPECT_LT(lowest, -0.03F);
    EXPECT_GT(lowest, -0.15F);
    EXPECT_NEAR(walker.view_height(), 0.0F, 0.005F);
}

}  // namespace
}  // namespace vw::client
