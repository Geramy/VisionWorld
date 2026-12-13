#include <VWClientCore/Movement/EvenGround.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kStepMetres = 1.4F / 90.0F;

/// Counts who asks for it.
class CountedGround : public IGround<CountedGround> {
public:
    float slope = 0.0F;
    float bumps = 0.0F;
    float lift = 0.0F;
    float known_up_to_x = 1e6F;
    std::uint64_t changes = 0;
    mutable int asked = 0;

private:
    friend IGround<CountedGround>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        ++asked;
        // Straight lines between the metres, as the land of a server has.
        const auto corner = [&](float a, float b) { return bumps * std::sin(a * 2.1F) * std::cos(b * 1.7F); };
        const auto a = std::floor(x);
        const auto b = std::floor(z);
        const auto bump = std::lerp(std::lerp(corner(a, b), corner(a + 1, b), x - a),
                                    std::lerp(corner(a, b + 1), corner(a + 1, b + 1), x - a), z - b);
        return {.height = 10.0F + lift + slope * (x + 0.5F * z) + bump, .is_known = x <= known_up_to_x};
    }
    /// So deep that nobody swims.
    [[nodiscard]] float do_sea_level() const { return -1000.0F; }
    [[nodiscard]] std::uint64_t do_number() const { return changes; }
};

/// As it was before it kept anything: a pattern that goes with the player.
float around_the_player(const CountedGround& ground, float x, float z) {
    const auto here = ground.at(x, z).height;
    float weights = 0.0F;
    float above = 0.0F;
    for (int east = -4; east <= 4; ++east) {
        for (int south = -4; south <= 4; ++south) {
            const auto away = std::hypot(static_cast<float>(east), static_cast<float>(south)) / 4.0F;
            if (away < 1.0F) {
                const auto weight = 1.0F + std::cos(std::numbers::pi_v<float> * away);
                weights += weight;
                above += weight * (ground.at(x + static_cast<float>(east) * 0.75F,
                                             z + static_cast<float>(south) * 0.75F).height - here);
            }
        }
    }
    return here + above / weights;
}

float even_at(EvenGround<CountedGround>& even, const CountedGround& ground, float x, float z) {
    return even.height_at(x, z, ground.at(x, z).height);
}

TEST(EvenGroundTest, IsWhereItWasWhenItAskedForAllAnew) {
    struct Land {
        float slope;
        float bumps;
        float furthest;
    };
    // Up to the steepest that anyone can walk on.
    for (const auto& land : {Land{0.0F, 0.0F, 1e-5F}, Land{0.75F, 0.0F, 1e-4F}, Land{0.2F, 0.2F, 0.004F}}) {
        CountedGround ground;
        ground.slope = land.slope;
        ground.bumps = land.bumps;
        EvenGround<CountedGround> even{ground};
        float furthest = 0.0F;
        float largest_jerk = 0.0F;
        float last = 0.0F;
        for (int i = 0; i < 5000; ++i) {
            const auto x = -30.0F + static_cast<float>(i) * kStepMetres * 0.8F;
            const auto z = 12.0F - static_cast<float>(i) * kStepMetres * 0.6F;
            const auto apart = even_at(even, ground, x, z) - around_the_player(ground, x, z);
            furthest = std::max(furthest, std::abs(apart));
            largest_jerk = i > 0 ? std::max(largest_jerk, std::abs(apart - last)) : 0.0F;
            last = apart;
        }
        EXPECT_LT(furthest, land.furthest) << "slope " << land.slope << ", bumps " << land.bumps;
        EXPECT_LT(largest_jerk, 0.0005F) << "slope " << land.slope << ", bumps " << land.bumps;
    }
}

TEST(EvenGroundTest, WhoStandsAsksForNothing) {
    CountedGround ground;
    EvenGround<CountedGround> even{ground};
    static_cast<void>(even.height_at(3.1F, -2.2F, 10.0F));
    ground.asked = 0;
    static_cast<void>(even.height_at(3.1F, -2.2F, 10.0F));
    EXPECT_EQ(ground.asked, 0);
}

TEST(EvenGroundTest, WhoWalksAsksForLittle) {
    CountedGround ground;
    EvenGround<CountedGround> even{ground};
    static_cast<void>(even.height_at(0.0F, 0.0F, 10.0F));
    ground.asked = 0;
    constexpr int kFrames = 900;
    for (int i = 0; i < kFrames; ++i) {
        static_cast<void>(even.height_at(static_cast<float>(i) * kStepMetres, 0.0F, 10.0F));
    }
    EXPECT_GT(ground.asked, 0);
    EXPECT_LT(ground.asked, kFrames / 4);
}

TEST(EvenGroundTest, AsksAnewWhenTheGroundChanged) {
    CountedGround ground;
    EvenGround<CountedGround> even{ground};
    EXPECT_FLOAT_EQ(even_at(even, ground, 5.0F, 5.0F), 10.0F);
    ground.lift = 2.0F;
    ++ground.changes;
    EXPECT_FLOAT_EQ(even_at(even, ground, 5.0F, 5.0F), 12.0F);
}

TEST(EvenGroundTest, KeepsPlacesApartThatShareAPlaceInWhatIsKept) {
    CountedGround ground;
    ground.slope = 0.5F;
    EvenGround<CountedGround> even{ground};
    // 12 m are 16 steps of the grid.
    for (const auto x : {1.0F, 13.0F, -11.0F, 1.0F, 1e5F, 1.0F}) {
        EXPECT_NEAR(even_at(even, ground, x, 0.0F), 10.0F + 0.5F * x, 0.02F) << x;
    }
}

TEST(EvenGroundTest, UnknownLandIsLevelWithThePlayer) {
    CountedGround ground;
    ground.known_up_to_x = 0.1F;
    EvenGround<CountedGround> even{ground};
    EXPECT_FLOAT_EQ(even_at(even, ground, 0.0F, 0.0F), 10.0F);
}

}  // namespace
}  // namespace vw::client
