#include "../World/TestWorld.hpp"

#include <VWPhysics/Cars/ICars.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::physics::test {
namespace {

constexpr BodyId kCar{0};
constexpr float kKilograms = 1'200.0F;

/// A road that climbs so many metres on each metre to the north, 50 m above the land.
class OneCar : public ICars<OneCar> {
public:
    static constexpr PartId kId{40};
    explicit OneCar(float slope = 0.0F) : slope_(slope) {}

    CarWishes& wishes() { return car_.wishes; }
    [[nodiscard]] const CarMake& make() const { return car_.make; }
    /// How far a place is above the road, straight up.
    [[nodiscard]] double above(const globe::Place& place) const {
        const auto north = (place.from_centre() - middle_).dot(field_.north);
        return place.height() - 50.0 - slope_ * north;
    }

private:
    friend class ICars<OneCar>;

    [[nodiscard]] const Car* do_car(const BodyCard& card) const {
        return card.body == kCar ? &car_ : nullptr;
    }
    [[nodiscard]] std::optional<Road> do_road_below(const globe::Place& from, const Real3& way,
                                                    float metres, BodyId) const {
        const auto up = Real3::from(from.up());
        const auto normal = (up - Real3::from(field_.north) * slope_).normalized();
        const auto closer = -way.dot(normal);
        const auto straight = static_cast<float>(above(from)) * up.dot(normal);
        if (closer <= 0.1F || straight < 0.0F || straight / closer > metres) {
            return std::nullopt;
        }
        return Road{.metres = straight / closer, .normal = normal};
    }

    Field field_;
    globe::Vector middle_ = field_.at(0.0, 0.0, 50.0).from_centre();
    Car car_{.make = CarMake::small_car()};
    float slope_;
};

class DrivingTest : public testing::Test {
protected:
    using World = decltype(world_with(Waves{}, Settings{}, 1, OneCar{}));

    [[nodiscard]] static World on_a_road(float slope = 0.0F, unsigned threads = 1) {
        return world_with(Waves{}, Settings{}, threads, OneCar{slope});
    }
    /// Looking north, a little above the road.
    void put(World& world, float metres_per_second = 0.0F, double height = 0.63) {
        BodyKind kind = *catalogue().find(kBox);
        kind.scale = {1.7F, 0.7F, 4.0F};
        kind.kilograms = kKilograms;
        ASSERT_EQ(world.put({.card = {kCar, kBox},
                             .made = kind,
                             .place = field_.beside(0.0, 0.0, 50.0 + height),
                             .turn = field_.turn(),
                             .speed = Real3::from(field_.north) * metres_per_second}),
                  Refusal::None);
    }
    void run(World& world, double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * kASecond); ++i) {
            world.step();
        }
    }
    [[nodiscard]] double went_north(const World& world) const {
        return (world.look_at(kCar)->place.from_centre() -
                field_.beside(0.0, 0.0, 50.0).from_centre()).dot(field_.north);
    }
    [[nodiscard]] static float upright(const World& world) {
        const auto car = *world.look_at(kCar);
        return car.turn.apply({0.0F, 1.0F, 0.0F}).dot(Real3::from(car.place.up()));
    }

    Field field_;
};

TEST_F(DrivingTest, ComesToRestOnItsSprings) {
    auto world = on_a_road();
    put(world, 0.0F, 1.5);
    run(world, 6.0);
    const auto car = *world.look_at(kCar);
    EXPECT_TRUE(car.is_asleep);
    // 15 cm below the middle, 15 cm of spring that are left, and the wheel itself.
    EXPECT_NEAR(world.part<OneCar>().above(car.place), 0.62, 0.01);
    EXPECT_GT(upright(world), 0.9999F);
}

TEST_F(DrivingTest, SpeedsUpAndBrakesAsCarsDo) {
    auto world = on_a_road();
    put(world);
    world.part<OneCar>().wishes().ahead = 1.0F;
    auto seconds = 0.0;
    while (world.look_at(kCar)->speed.length() < 27.8F && seconds < 30.0) {
        run(world, 0.1);
        seconds += 0.1;
    }
    EXPECT_GT(seconds, 5.0);
    EXPECT_LT(seconds, 12.0) << "from 0 to 100 km/h";

    world.part<OneCar>().wishes() = {.brake = 1.0F};
    const auto began = went_north(world);
    run(world, 8.0);
    EXPECT_LT(world.look_at(kCar)->speed.length(), 0.02F);
    const auto way = went_north(world) - began;
    EXPECT_GT(way, 35.0);
    EXPECT_LT(way, 50.0) << "v * v / (2 * 9.81) are 39 m, and the tyres need their time";
    EXPECT_GT(upright(world), 0.999F);
}

TEST_F(DrivingTest, GoesBackwardsAfterItStopped) {
    auto world = on_a_road();
    put(world, 10.0F);
    world.part<OneCar>().wishes().ahead = -1.0F;
    run(world, 5.0);
    EXPECT_LT(world.look_at(kCar)->speed.dot(Real3::from(field_.north)), -5.0F);
}

TEST_F(DrivingTest, TurnsSharplyWhenSlowAndNeverTurnsOver) {
    for (const auto speed : {4.0F, 15.0F, 35.0F}) {
        auto world = on_a_road();
        put(world, speed);
        auto& wishes = world.part<OneCar>().wishes();
        wishes.aside = 1.0F;
        auto lowest = 1.0F;
        for (int i = 0; i < 6 * kASecond; ++i) {
            const auto now = world.look_at(kCar)->speed.length();
            wishes.ahead = std::clamp(speed - now, 0.0F, 1.0F);
            world.step();
            lowest = std::min(lowest, upright(world));
        }
        const auto car = *world.look_at(kCar);
        const auto turns = -car.spin.dot(Real3::from(car.place.up()));
        EXPECT_GT(lowest, 0.97F) << speed;
        EXPECT_GT(turns, 0.0F) << "to the right";
        const auto across = turns * car.speed.length();
        EXPECT_LT(across, 10.0F) << speed;
        EXPECT_GT(across, speed < 5.0F ? 3.0F : 5.0F) << speed;
        const auto rear = car.speed + car.spin.cross(car.turn.apply({0.0F, 0.0F, 1.3F}));
        const auto slips = std::fabs(car.turn.apply({1.0F, 0.0F, 0.0F}).dot(rear));
        EXPECT_LT(slips, 0.1F * car.speed.length()) << speed << ", the wheels that do not steer";
    }
}

TEST_F(DrivingTest, AParkedCarStaysOnASteepRoad) {
    auto world = on_a_road(0.25F);
    put(world, 0.0F, 0.75);
    run(world, 5.0);
    const auto before = went_north(world);
    run(world, 60.0);
    EXPECT_NEAR(went_north(world), before, 0.02);
    EXPECT_TRUE(world.look_at(kCar)->is_asleep);

    world.part<OneCar>().wishes().ahead = 1.0F;
    world.push(kCar, {});
    run(world, 5.0);
    EXPECT_GT(went_north(world), before + 5.0) << "and drives on upwards";
}

/// Whoever sits in it feels every jolt.
TEST_F(DrivingTest, RollsSmoothlyOnALevelRoad) {
    auto world = on_a_road();
    put(world, 30.0F);
    world.part<OneCar>().wishes().ahead = 0.3F;
    run(world, 3.0);
    auto before = world.look_at(kCar)->speed;
    for (int i = 0; i < 10 * kASecond; ++i) {
        world.step();
        const auto car = *world.look_at(kCar);
        const auto up = Real3::from(car.place.up());
        EXPECT_LT(std::fabs((car.speed - before).dot(up)) * static_cast<float>(kASecond), 0.05F);
        EXPECT_LT(car.spin.length(), 0.005F);
        before = car.speed;
    }
}

TEST_F(DrivingTest, TheSameOnAnyNumberOfThreads) {
    const auto drive = [&](unsigned threads) {
        auto world = on_a_road(0.05F, threads);
        put(world, 20.0F);
        drop(world, 100, 20.0, 1);
        for (int i = 0; i < 10 * kASecond; ++i) {
            world.part<OneCar>().wishes() = {.ahead = 0.5F,
                                             .aside = i / 40 % 2 == 0 ? 0.6F : -0.6F};
            world.step();
        }
        return Fingerprint::of(world, 101);
    };
    EXPECT_EQ(drive(1), drive(4));
}

}  // namespace
}  // namespace vw::physics::test
