#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::globe {
namespace {

void expect_right_angles(const LocalFrame& frame) {
    EXPECT_NEAR(frame.right().length(), 1.0, 1.0e-14);
    EXPECT_NEAR(frame.back().length(), 1.0, 1.0e-14);
    EXPECT_NEAR(frame.right().dot(frame.up()), 0.0, 1.0e-14);
    EXPECT_NEAR(frame.right().dot(frame.back()), 0.0, 1.0e-14);
}

TEST(LocalFrameTest, FacesNorthEverywhere) {
    const auto frame = LocalFrame::facing_north(Place::above(Vector{0.0, 0.0, 1.0}, 0.0));
    EXPECT_EQ(frame.right(), (Vector{1.0, 0.0, 0.0}));
    EXPECT_EQ(frame.turn_to({0.0, 0.0, -1.0}), (Vector{0.0, 1.0, 0.0}));
    const auto high = LocalFrame::facing_north(Place::above(Vector{0.5, 0.7, -0.4}.normalized(), 9.0));
    EXPECT_GT(high.turn_to({0.0, 0.0, -1.0}).y, 0.0);
    EXPECT_NEAR(high.right().y, 0.0, 1.0e-15);
    expect_right_angles(high);
}

TEST(LocalFrameTest, WorksAtThePoles) {
    for (const auto y : {-1.0, 1.0}) {
        const auto pole = Place::above(Vector{0.0, y, 0.0}, 0.0);
        const auto frame = LocalFrame::facing_north(pole);
        expect_right_angles(frame);
        EXPECT_NEAR(frame.from(pole.moved({100.0, 0.0, 0.0}, 0.0)).x, 100.0, 1.0e-4);
    }
}

TEST(LocalFrameTest, PlacesComeBackExactly) {
    const auto frame = LocalFrame::facing_north(Place::above(Vector{0.1, -0.9, 0.3}.normalized(), 50.0));
    for (const auto& local : {Vector{1.0, 2.0, 3.0}, Vector{-250.0, 10.0, 400.0}, Vector{9'000.0, 0.0, 1.0}}) {
        const auto place = frame.at(local);
        EXPECT_LT((frame.from(place) - local).length(), 2.0e-5);
        EXPECT_EQ(frame.at(frame.from(place)), place);
    }
}

/// What someone sees must not move when the frame under them does, however fast they go.
TEST(LocalFrameTest, IsCarriedAlongWithoutAJump) {
    auto place = Place::above(Vector{0.02, 1.0, 0.01}.normalized(), 2.0);
    auto frame = LocalFrame::facing_north(place);
    for (const auto step : {0.05, 8.0, 300.0}) {
        for (auto i = 0; i < 2'000; ++i) {
            const auto ahead = frame.turn_to({0.3, 0.0, -1.0}).normalized();
            const auto thing = frame.at({20.0, 1.0, -30.0});
            const auto next = place.moved(ahead * step, 0.0);
            const auto moved = frame.carried_to(next);
            const auto before = frame.from(thing) - frame.from(next);
            const auto after = moved.from(thing) - moved.from(next);
            // It leans by what the ground bends on the way, which is nearly nothing.
            const auto bend = step / Ball::kRadiusMetres;
            EXPECT_LT((after - before).length(), (40.0 + step) * bend + 1.0e-9);
            place = next;
            frame = moved;
        }
    }
    expect_right_angles(frame);
}

/// Straight on in the frame is straight on over the planet: one comes back to the start, and
/// the frame with one, as a great circle does not turn what is carried along it.
TEST(LocalFrameTest, ComesBackAfterAWalkOverBothPoles) {
    const auto start = Place::above(Vector{0.0, 0.0, 1.0}, 0.0);
    const auto first = LocalFrame::facing_north(start);
    auto frame = first;
    constexpr auto kSteps = 20'000;
    const auto step = 2.0 * std::numbers::pi * Ball::kRadiusMetres / kSteps;
    auto furthest_north = 0.0;
    for (auto i = 0; i < kSteps; ++i) {
        frame = frame.carried_to(frame.origin().moved(frame.turn_to({0.0, 0.0, -step}), 0.0));
        furthest_north = std::max(furthest_north, frame.up().y);
    }
    EXPECT_NEAR(furthest_north, 1.0, 1.0e-6);
    EXPECT_LT((frame.origin() - start).length(), 1.0);
    EXPECT_LT((frame.right() - first.right()).length(), 1.0e-6);
}

TEST(LocalFrameTest, FindsAFrameOnTheOtherSideToo) {
    const auto frame = LocalFrame::facing_north(Place::above(Vector{0.0, 0.6, 0.8}, 0.0));
    expect_right_angles(frame.carried_to(Place::above(Vector{0.0, -0.6, -0.8}, 0.0)));
}

}  // namespace
}  // namespace vw::globe
