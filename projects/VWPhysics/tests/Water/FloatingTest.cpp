#include "../World/TestWorld.hpp"

#include <VWPhysics/Water/IWater.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::physics::test {
namespace {

constexpr double kSurface = 40.0;
constexpr BodyId kThing{0};

/// A lake 40 m deep, maybe with a stream to the east.
class Lake : public IWater<Lake> {
public:
    static constexpr PartId kId{30};
    explicit Lake(float stream = 0.0F) : stream_(Real3::from(Field{}.east) * stream) {}

private:
    friend class IWater<Lake>;
    [[nodiscard]] std::optional<WaterHere> do_water_at(const globe::Place& place) const {
        return WaterHere{.metres_over = static_cast<float>(kSurface - place.height()),
                         .up = Real3::from(place.up()),
                         .stream = stream_};
    }

    Real3 stream_;
};

class FloatingTest : public testing::Test {
protected:
    using World = decltype(world_with(Waves{}, Settings{}, 1, Lake{}));

    void put(World& world, KindId shape, const Real3& size, float kilograms, double height,
             const Real3& turned = {}) {
        BodyKind kind = *catalogue().find(shape);
        kind.scale = size;
        kind.kilograms = kilograms;
        ASSERT_EQ(world.put({.card = {kThing, shape},
                             .made = kind,
                             .place = field_.beside(0.0, 0.0, height),
                             .turn = field_.turn().turned_by(turned)}),
                  Refusal::None);
    }
    void run(World& world, double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * kASecond); ++i) {
            world.step();
        }
    }

    Field field_;
    World lake_ = world_with(Waves{}, Settings{}, 1, Lake{});
};

TEST_F(FloatingTest, ABallFloatsAsDeepAsItsWeightSays) {
    const auto volume = 4.18879 * 0.2 * 0.2 * 0.2;
    for (const auto density : {60.0, 500.0, 900.0}) {
        auto world = world_with(Waves{}, Settings{}, 1, Lake{});
        put(world, kBall, {0.4F, 0.4F, 0.4F}, static_cast<float>(volume * density), kSurface + 2.0);
        run(world, 40.0);
        const auto ball = *world.look_at(kThing);
        EXPECT_TRUE(ball.is_asleep) << density;
        // The part of its volume that is under water is its weight compared with water.
        const auto under = (kSurface - ball.place.height() + 0.2) / 0.4;
        EXPECT_NEAR(under * under * (3.0 - 2.0 * under), density / 1'000.0, 0.03) << density;
    }
}

TEST_F(FloatingTest, NothingShootsUpFasterThanItShould) {
    // A beach ball that somebody held 3 m under water.
    put(lake_, kBall, {0.4F, 0.4F, 0.4F}, 0.2F, kSurface - 3.0);
    auto highest = 0.0;
    auto fastest = 0.0F;
    for (int i = 0; i < 5 * kASecond; ++i) {
        lake_.step();
        highest = std::max(highest, lake_.look_at(kThing)->place.height() - kSurface);
        fastest = std::max(fastest, lake_.look_at(kThing)->speed.length());
    }
    EXPECT_GT(fastest, 1.0F);
    EXPECT_LT(fastest, 4.0F);
    EXPECT_LT(highest, 1.0);
}

TEST_F(FloatingTest, APlankTurnsFlatAndAStoneSinksEvenly) {
    put(lake_, kBox, {2.0F, 0.1F, 0.5F}, 60.0F, kSurface - 1.0, {0.0F, 0.0F, 1.2F});
    run(lake_, 30.0);
    const auto plank = *lake_.look_at(kThing);
    const auto up = Real3::from(plank.place.up());
    EXPECT_GT(std::fabs(plank.turn.apply({0.0F, 1.0F, 0.0F}).dot(up)), 0.99F);
    EXPECT_NEAR(plank.place.height(), kSurface - 0.01, 0.01) << "6 of its 10 cm are under water";

    auto world = world_with(Waves{}, Settings{}, 1, Lake{});
    put(world, kBall, {0.2F, 0.2F, 0.2F}, 10.9F, kSurface - 1.0);
    run(world, 3.0);
    const auto first = world.look_at(kThing)->speed.length();
    run(world, 2.0);
    EXPECT_NEAR(world.look_at(kThing)->speed.length(), first, 0.02F * first);
    // Where drag and weight are even: sqrt(2 * 6.71 * 9.81 / (1000 * 0.47 * 0.0314)).
    EXPECT_NEAR(first, 2.99F, 0.4F);
    run(world, 20.0);
    EXPECT_TRUE(world.look_at(kThing)->is_asleep);
    EXPECT_NEAR(world.look_at(kThing)->place.height(), 0.1, 0.02) << "on the ground of the lake";
}

TEST_F(FloatingTest, AStreamCarriesThingsAlong) {
    auto river = world_with(Waves{}, Settings{}, 1, Lake{1.5F});
    put(river, kBox, {1.0F, 1.0F, 1.0F}, 400.0F, kSurface);
    run(river, 20.0);
    const auto speed = river.look_at(kThing)->speed;
    EXPECT_NEAR(speed.dot(Real3::from(field_.east)), 1.5F, 0.05F);
    EXPECT_FALSE(river.look_at(kThing)->is_asleep);
}

/// Whatever its form and weight, nothing starts to swing by itself.
TEST_F(FloatingTest, EverythingComesToRest) {
    for (const auto shape : {kBall, kBox, kCapsule}) {
        for (const auto size : {0.02F, 0.1F, 1.0F, 8.0F}) {
            const auto volume = catalogue().find(ShapeId{static_cast<std::uint16_t>(shape)})
                                    ->scaled({size, size, size}).cubic_metres;
            for (const auto density : {20.0F, 300.0F, 950.0F}) {
                if (shape == kCapsule && size < 0.1F) {
                    continue;  // Thinner than anything may be.
                }
                auto world = world_with(Waves{}, Settings{}, 1, Lake{});
                put(world, shape, {size, size, size}, volume * density, kSurface + size,
                    {0.3F, 0.2F, 0.5F});
                run(world, 60.0);
                EXPECT_LT(world.look_at(kThing)->speed.length(), 0.05F)
                    << static_cast<int>(shape) << ", " << size << " m, " << density;
                EXPECT_LT(world.look_at(kThing)->spin.length(), 0.15F)
                    << static_cast<int>(shape) << ", " << size << " m, " << density;
            }
        }
    }
}

TEST_F(FloatingTest, ARaftThatCarriesSomethingDriftsOnSlowly) {
    constexpr BodyId kCrate{1};
    auto river = world_with(Waves{}, Settings{}, 1, Lake{0.15F});
    put(river, kBox, {3.0F, 0.3F, 3.0F}, 800.0F, kSurface);
    run(river, 10.0);
    BodyKind crate = *catalogue().find(kBox);
    crate.scale = {0.4F, 0.4F, 0.4F};
    const auto raft = river.look_at(kThing)->place;
    ASSERT_EQ(river.put({.card = {kCrate, kBox}, .made = crate, .place = raft.moved({}, 0.4),
                         .turn = field_.turn()}),
              Refusal::None);
    run(river, 10.0);
    const auto before = river.look_at(kCrate)->place;
    run(river, 20.0);
    EXPECT_GT((river.look_at(kCrate)->place - before).length(), 2.0);
    EXPECT_GT(river.look_at(kCrate)->place.height(), kSurface);
}

}  // namespace
}  // namespace vw::physics::test
