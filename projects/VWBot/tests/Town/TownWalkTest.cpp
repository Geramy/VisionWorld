#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/TownHouses.hpp>
#include <VWBot/Town/TownPlan.hpp>
#include <VWClientCore/Land/LandAhead.hpp>
#include <VWClientCore/Things/SolidThings.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

namespace vw::bot {
namespace {

constexpr float kLand = 3.0F;

/// Somebody who walks through the finished town as the app lets them.
class TownWalkTest : public testing::Test {
protected:
    void SetUp() override {
        client::ThingsMoment moment;
        std::map<things::ThingSquare, std::vector<things::Thing>> squares;
        std::uint64_t count = 0;
        for (const auto& piece : TownPlan::make([](float, float) { return kLand; })) {
            squares[things::ThingSquare::containing(city_, piece.pose.place)].push_back(
                {.id = ThingId{++count}, .form = piece.form, .pose = piece.pose});
        }
        for (auto& [square, things] : squares) {
            moment.squares[square] = std::make_shared<const std::vector<things::Thing>>(std::move(things));
        }
        do {
            solid_.follow(moment, scene_);
        } while (!solid_.is_complete());
    }

    [[nodiscard]] wire::Vec3 in_scene(float x, float z) const {
        return scene_.from(frame_.world(things::ThingPlace::at({x, kLand, z})));
    }

    void appear(float x, float z) { feet_ = in_scene(x, z); }

    /// In short steps straight there. Returns whether they arrive.
    bool walk_to(float x, float z) {
        // A millimetre more or less meets other edges.
                constexpr float kNear = 0.1F;
        const auto there = in_scene(x, z);
        const auto enough = static_cast<int>(2.0F * std::hypot(there.x() - feet_.x(), there.z() - feet_.z()) / step_) + 50;
        for (int steps = 0; steps < enough; ++steps) {
            const auto to_x = there.x() - feet_.x();
            const auto to_z = there.z() - feet_.z();
            const auto metres = std::hypot(to_x, to_z);
            if (metres < kNear) {
                return true;
            }
            const auto step = solid_.in_the_way().allowed(feet_, {to_x / metres * step_, to_z / metres * step_}, 1.0F);
            feet_ = {feet_.x() + step.x, feet_.y(), feet_.z() + step.z};
            feet_ = {feet_.x(), solid_.in_the_way().floor_at(feet_, there.y(), 1.0F).value_or(there.y()), feet_.z()};
        }
        const auto stuck = frame_.local(scene_.at(feet_));
        ADD_FAILURE() << "stuck at " << stuck.x << " " << stuck.y << " " << stuck.z;
        return false;
    }

    [[nodiscard]] float metres_up() const { return feet_.y() - in_scene(0.0F, 0.0F).y(); }

    land::CityPlace city_ = land::CityPlace::facing_north(client::LandAhead::start());
    things::CityFrame frame_{city_};
    client::Scene scene_{frame_.on_ground(128.0F, 512.0F)};
    client::SolidThings solid_;
    wire::Vec3 feet_;
    float step_ = 0.023F;
};

TEST_F(TownWalkTest, EverybodyCanEnterEveryHouseAndComeOutAgain) {
    for (const auto& house : TownHouses::kAll) {
        const auto& plan = house.plan;
        SCOPED_TRACE(testing::Message() << "the house at " << house.x << ", " << house.z);
        const auto go = [&](float x, float z) {
            const auto way = Carpenter::about_y(house.yaw).turn({x, 0.0F, z});
            return walk_to(house.x + way.x, house.z + way.z);
        };
        const auto side = plan.door_side();
        const auto inner_x = plan.wide / 2.0F - HousePlan::kWall;
        const auto inner_z = plan.deep / 2.0F - HousePlan::kWall;
        const auto before = plan.deep / 2.0F + 2.6F;
        const auto way = Carpenter::about_y(house.yaw).turn({plan.door_x(), 0.0F, before});
        appear(house.x + way.x, house.z + way.z);

        EXPECT_TRUE(go(plan.door_x(), inner_z - 1.0F)) << "through the door";
        if (plan.has_upper_floor) {
            const auto beside_stairs = -inner_z + 1.6F;
            const auto on_stairs = -inner_z + 0.55F;
            const auto foot = -side * (inner_x - 0.4F);
            const auto top = side * (inner_x - 0.4F);
            EXPECT_TRUE(go(plan.door_x(), beside_stairs)) << "along the room";
            EXPECT_TRUE(go(foot, beside_stairs)) << "to the stairs";
            EXPECT_TRUE(go(foot, on_stairs)) << "before the stairs";
            for (int climb = 0; climb < 25; ++climb) {
                step_ = 0.0113F + 0.00117F * static_cast<float>(climb);
                EXPECT_TRUE(go(top, on_stairs)) << "up the stairs";
                EXPECT_GT(metres_up(), HousePlan::kStorey - 0.1F);
                EXPECT_TRUE(go(foot, on_stairs)) << "down the stairs";
                EXPECT_LT(metres_up(), 1.0F);
            }
            EXPECT_TRUE(go(top, on_stairs)) << "up the stairs";
            EXPECT_TRUE(go(top, 0.5F)) << "into the room above";
            EXPECT_GT(metres_up(), HousePlan::kStorey - 0.1F);
            EXPECT_TRUE(go(top, on_stairs)) << "back to the stairs";
            EXPECT_TRUE(go(foot, on_stairs)) << "down the stairs";
            EXPECT_LT(metres_up(), 1.0F);
            EXPECT_TRUE(go(foot, beside_stairs)) << "off the stairs";
            EXPECT_TRUE(go(plan.door_x(), beside_stairs)) << "along the room again";
            EXPECT_TRUE(go(plan.door_x(), inner_z - 1.0F)) << "to the door";
        }
        EXPECT_TRUE(go(plan.door_x(), before)) << "out again";
        EXPECT_LT(metres_up(), 0.3F);
    }
}

TEST_F(TownWalkTest, TheMainStreetIsFreeFromTheGateToTheSquare) {
    appear(TownPlan::kArrivalX, TownPlan::kMainStreetZ);
    EXPECT_TRUE(walk_to(112.0F, TownPlan::kMainStreetZ));
    EXPECT_TRUE(walk_to(120.0F, 506.0F)) << "onto the square, beside the fountain";
}

}  // namespace
}  // namespace vw::bot
