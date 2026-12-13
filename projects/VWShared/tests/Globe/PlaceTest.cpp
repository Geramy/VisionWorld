#include <VWShared/Globe/Place.hpp>

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cmath>
#include <numbers>
#include <vector>

namespace vw::globe {
namespace {

constexpr auto kAround = 2.0 * std::numbers::pi * Ball::kRadiusMetres;

/// Both poles, the equator, and places between, also where three drawers for land meet.
std::vector<Vector> directions() {
    std::vector<Vector> all;
    for (const auto x : {-1.0, 0.0, 1.0}) {
        for (const auto y : {-1.0, 0.0, 0.3, 1.0}) {
            for (const auto z : {-1.0, 0.0, 1.0}) {
                if (x != 0.0 || y != 0.0 || z != 0.0) {
                    all.push_back(Vector{x, y, z}.normalized());
                }
            }
        }
    }
    return all;
}

/// Some direction along the ground.
Vector along_ground(const Vector& up) {
    return up.cross(Vector{0.36, 0.48, 0.8}).normalized();
}

TEST(PlaceTest, ComesBackToTheSameBytes) {
    for (const auto& up : directions()) {
        for (const auto height : {-9'000.0, 0.0, 1.7, 8'000.0, 400'000.0}) {
            const auto place = Place::above(up, height);
            EXPECT_EQ(Place::at(place.from_centre()), place);
            EXPECT_NEAR(place.height(), height, 2.0e-5);
            EXPECT_NEAR((place.up() - up).length() * Ball::kRadiusMetres, 0.0, 2.0e-5);
        }
    }
}

TEST(PlaceTest, DifferencesAreExact) {
    const auto place = Place::above(Vector{0.6, 0.0, 0.8}, 1.0);
    const Place beside{place.x + 3, place.y - 5, place.z + 65'536};
    EXPECT_EQ(beside - place, (Vector{3.0 / 65'536.0, -5.0 / 65'536.0, 1.0}));
    EXPECT_EQ(Place::at(place.from_centre() + (beside - place)), beside);
}

TEST(PlaceTest, PullsTowardsTheCentreAndLessFarOut) {
    const auto up = Vector{2.0, -1.0, 2.0}.normalized();
    const auto on_ground = Ball::gravity_at(up * Ball::kRadiusMetres);
    EXPECT_NEAR((on_ground + up * Ball::kGravity).length(), 0.0, 1.0e-12);
    const auto far_out = Ball::gravity_at(up * (2.0 * Ball::kRadiusMetres));
    EXPECT_NEAR((far_out + up * (Ball::kGravity / 4.0)).length(), 0.0, 1.0e-12);
}

TEST(PlaceTest, StraightOnLeadsAroundThePlanet) {
    for (const auto& up : directions()) {
        const auto start = Place::above(up, 2.0);
        auto way = along_ground(up);
        auto place = start;
        constexpr auto kSteps = 1'000;
        for (auto step = 0; step < kSteps; ++step) {
            const auto next = place.moved(way * (kAround / kSteps), 0.0);
            // Goes on as it arrived: what is ahead turns with the ground.
            const auto axis = place.up().cross(way).normalized();
            way = axis.cross(next.up());
            place = next;
        }
        EXPECT_LT((place - start).length(), 0.1);
    }
}

TEST(PlaceTest, OneLongWayIsTheSameAsManyShortOnes) {
    const auto start = Place::above(Vector{0.0, 1.0, 0.0}, 0.0);
    const Vector way{1.0, 0.0, 0.0};
    const auto quarter = start.moved(way * (kAround / 4.0), 0.0);
    EXPECT_LT((quarter - Place::above(way, 0.0)).length(), 0.01);
    EXPECT_LT((start.moved(way * kAround, 0.0) - start).length(), 0.01);
}

TEST(PlaceTest, ClimbsAndGoesAtOnce) {
    const auto start = Place::above(Vector{0.0, 0.0, 1.0}, 10.0);
    const auto end = start.moved({3.0, 4.0, 77.0}, 5.0);
    EXPECT_NEAR(end.height(), 15.0, 2.0e-5);
    EXPECT_NEAR(std::hypot((end - start).x, (end - start).y), 5.0, 1.0e-4);
    EXPECT_EQ(start.moved({}, 0.0), start);
}

TEST(PlaceTest, RefusesWhatNobodyCanMean) {
    EXPECT_TRUE(Place::above(Vector{0.0, 1.0, 0.0}, 30'000'000.0).is_valid());
    EXPECT_FALSE(Place{}.is_valid());
    EXPECT_FALSE((Place{INT64_MIN, 0, 0}.is_valid()));
    EXPECT_FALSE((Place{0, INT64_MAX, 0}.is_valid()));
}

/// Every processor has to come to the same bytes. The numbers are from arm64.
TEST(PlaceTest, IsTheSameOnEveryProcessor) {
    std::uint64_t digest = 14'695'981'039'346'656'037U;
    const auto add = [&digest](std::uint64_t bits) { digest = (digest ^ bits) * 1'099'511'628'211U; };
    for (const auto& up : directions()) {
        auto place = Place::above(up, 123.4);
        for (auto step = 1; step < 200; ++step) {
            place = place.moved(along_ground(place.up()) * (step * 37.31), 0.01);
            const auto pull = Ball::gravity_at(place.from_centre());
            for (const auto steps : {place.x, place.y, place.z}) {
                add(static_cast<std::uint64_t>(steps));
            }
            for (const auto part : {pull.x, pull.y, pull.z}) {
                add(std::bit_cast<std::uint64_t>(part));
            }
        }
    }
    EXPECT_EQ(digest, 18'308'316'905'209'507'499U);
}

}  // namespace
}  // namespace vw::globe
