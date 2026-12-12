#include <VWClientCore/Jump/HopDetector.hpp>

#include "BodyMoves.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

constexpr float kStanding = 1.45F;
constexpr float kSeated = 1.00F;

struct Watched {
    int hops = 0;
    /// Seconds from the start to the last hop.
    double hopped_at = 0.0;
    float highest = 0.0F;
    float last_up = 0.0F;
};

Watched watch(const BodyMoves& moves, unsigned seed = 1) {
    HopDetector detector;
    Watched watched;
    auto seconds = 100.0;
    for (const auto height : moves.measured(seed)) {
        seconds += BodyMoves::kFrameSeconds;
        if (detector.watch(seconds, height)) {
            ++watched.hops;
            watched.hopped_at = seconds - 100.0;
        }
        watched.highest = std::max(watched.highest, detector.metres_up());
        watched.last_up = detector.metres_up();
    }
    return watched;
}

TEST(HopDetectorTest, EachHopCountsOnce) {
    for (const auto metres : {0.10F, 0.15F, 0.25F, 0.40F}) {
        for (const auto bend : {0.06F, 0.15F, 0.35F}) {
            for (unsigned seed = 1; seed <= 20; ++seed) {
                const auto moves = BodyMoves{kStanding}.hold(2).hop(metres, bend).hold(1).hop(metres, bend).hold(1);
                const auto watched = watch(moves, seed);
                EXPECT_EQ(watched.hops, 2) << metres << " m up, bending " << bend;
                EXPECT_LE(watched.highest, metres);
                EXPECT_FLOAT_EQ(watched.last_up, 0.0F);
            }
        }
    }
}

TEST(HopDetectorTest, NoticesSoonAfterTheFeetLeave) {
    const auto before = BodyMoves{kStanding}.hold(2).heights().size();
    const auto watched = watch(BodyMoves{kStanding}.hold(2).hop(0.2F).hold(1));
    ASSERT_EQ(watched.hops, 1);
    const auto took_off = static_cast<double>(before) * BodyMoves::kFrameSeconds + 0.3 +
                          2 * 0.21 / std::sqrt(2 * 9.81 * 0.2);
    EXPECT_LT(watched.hopped_at - took_off, 0.09);
}

TEST(HopDetectorTest, EverydayMovesAreNoHops) {
    for (unsigned seed = 1; seed <= 20; ++seed) {
        for (const auto seconds : {0.7F, 1.0F, 1.6F}) {
            EXPECT_EQ(watch(BodyMoves{kSeated}.hold(5).move_to(kStanding, seconds).hold(2), seed).hops, 0)
                << "stands up in " << seconds;
            EXPECT_EQ(watch(BodyMoves{kStanding}.hold(3).move_to(kSeated, seconds).hold(2), seed).hops, 0)
                << "sits down in " << seconds;
            EXPECT_EQ(watch(BodyMoves{kStanding}.hold(3).move_to(0.9F, 0.5F).hold(1).move_to(kStanding, seconds).hold(1), seed).hops, 0)
                << "crouches and gets up in " << seconds;
        }
        for (const auto step : {0.18F, 0.30F}) {
            EXPECT_EQ(watch(BodyMoves{kStanding}.hold(3).move_to(kStanding + step, 0.5F).hold(2), seed).hops, 0)
                << "steps onto " << step;
        }
        EXPECT_EQ(watch(BodyMoves{kStanding}.hold(3).sway(0.03F, 2.0F, 10), seed).hops, 0) << "walks";
        EXPECT_EQ(watch(BodyMoves{kStanding}.hold(3).sway(0.02F, 3.0F, 5), seed).hops, 0) << "nods";
        EXPECT_EQ(watch(BodyMoves{kStanding}.hold(60), seed).hops, 0) << "stands still";
    }
}

TEST(HopDetectorTest, ATrackerThatFindsTheHeadElsewhereIsNoHop) {
    EXPECT_EQ(watch(BodyMoves{kStanding}.hold(2).move_to(kStanding + 0.3F, 0.011F).hold(2)).hops, 0);
}

}  // namespace
}  // namespace vw::client
