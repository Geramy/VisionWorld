#include "../Ownership/LandTown.hpp"
#include "HonestWalker.hpp"

#include <VWServer/Things/ThingWalls.hpp>
#include <VWShared/Things/CityFrame.hpp>
#include <VWShared/Things/ThingTurn.hpp>

#include <cmath>
#include <numbers>
#include <random>

namespace vw::server {
namespace {

using namespace things;
using Way = ThingWalls::Way;

constexpr std::int32_t kColumn = 3;
constexpr std::int32_t kRow = -2;
const land::CityPlace kCity = kCities.at(kColumn, kRow);
constexpr float kLand = 20.0F;

/// Ann's city, with things that the books just have.
class ThingWallsTest : public LandTown {
protected:
    void SetUp() override {
        LandTown::SetUp();
        ASSERT_TRUE(enter(kAnn));
        stand(kAnn, ground_at(kColumn, kRow, 300, 300));
        claim(kAnn, kCity);
        step();
        const auto& land = desk_->books().land;
        city_ = land.ground_at(kCity)->areas().front()->city;
        land::LandChanges changes;
        changes.land.cities.put.push_back(*land.cities().find(city_));
        for (const auto* area : land.ground_at(kCity)->areas()) {
            changes.land.areas.put.push_back(*area);
        }
        books_.apply(changes);
    }

    /// `middle` is above a level land.
    Thing& put(Shape shape, const avatar::Vector3& metres, const avatar::Vector3& middle,
               float turned = 0.0F) {
        const auto mm = [](float m) { return static_cast<std::int32_t>(std::lround(m * 1'000)); };
        last_ = {.id = ThingId{++count_},
                 .form = {.shape = shape, .size = {mm(metres.x), mm(metres.y), mm(metres.z)}},
                 .pose = {.place = ThingPlace::at(middle + avatar::Vector3{0.0F, kLand, 0.0F}),
                          .turn = ThingTurn::about_up(turned)}};
        land::Changes<land::PlacedThing> changes;
        changes.put.push_back({.thing = last_, .city = city_, .place = kCity});
        books_.things.apply(changes);
        return last_;
    }
    /// 10 m long from west to east at z = 300, 3 m high.
    void put_wall() { put(Shape::Box, {10.0F, 3.0F, 0.2F}, {300.0F, 1.5F, 300.0F}); }

    [[nodiscard]] static wire::WorldPosition at(const avatar::Vector3& place) {
        return things::CityFrame{kCity}.world(avatar::Vector3{place.x, kLand + place.y, place.z});
    }
    [[nodiscard]] Way go(const avatar::Vector3& from, const avatar::Vector3& to,
                         float seconds = 0.03F, bool may_pass = false) const {
        return walls_.look_at(books_, {at(from), at(to), 1.0F, seconds},
                              [=](const land::PlacedThing&) { return may_pass; });
    }

    ThingWalls walls_;
    land::LandBooks books_;
    AreaId city_{};
    Thing last_;
    std::uint64_t count_ = 0;
};

TEST_F(ThingWallsTest, NobodyGoesThroughAWall) {
    EXPECT_EQ(go({300, 0, 299}, {300, 0, 301}), Way::Free) << "there is none yet";
    put_wall();
    EXPECT_EQ(go({300, 0, 299}, {300, 0, 301}), Way::Through);
    EXPECT_EQ(go({300, 0, 301}, {300, 0, 299}), Way::Through);
    EXPECT_EQ(go({300, 0, 299.7F}, {300, 0, 300.3F}), Way::Through);
    EXPECT_EQ(go({300, 0, 280}, {300, 0, 320}), Way::Through) << "in one large step";
    EXPECT_EQ(go({300, 0, 299}, {301, 0, 299}), Way::Free) << "along it";
    EXPECT_EQ(go({300, 0, 299}, {300, 0, 301}, 0.03F, true), Way::Free) << "it is theirs";
}

TEST_F(ThingWallsTest, WhoeverLeansIntoAWallComesOutWhereTheyWentIn) {
    put_wall();
    EXPECT_EQ(go({300, 0, 299}, {300, 0, 300}), Way::Inside);
    EXPECT_EQ(go({300, 0, 300}, {300, 0, 301}), Way::Free) << "it was built around them";
}

TEST_F(ThingWallsTest, PeopleGoAroundOverAndUnderThings) {
    put_wall();
    EXPECT_EQ(go({304.5F, 0, 299}, {304.5F, 0, 301}), Way::Free) << "around its end";
    EXPECT_EQ(go({300, 0, 299}, {300, 0, 301}, 3.0F), Way::Free) << "they were not heard for long";
    EXPECT_EQ(go({300, 3, 299}, {300, 3, 301}), Way::Free) << "on top of it";
    put(Shape::Box, {10.0F, 1.0F, 1.0F}, {320.0F, 0.5F, 300.0F});
    EXPECT_EQ(go({320, 0, 299}, {320, 0, 301}), Way::Free) << "in a jump";
    put(Shape::Box, {10.0F, 3.0F, 1.0F}, {340.0F, 2.8F, 300.0F});
    EXPECT_EQ(go({340, 0, 299}, {340, 0, 301}), Way::Free) << "ducked";
}

TEST_F(ThingWallsTest, AClosedHouseStaysClosed) {
    put(Shape::Box, {10.0F, 3.0F, 0.2F}, {300.0F, 1.5F, 295.0F});
    put(Shape::Box, {10.0F, 3.0F, 0.2F}, {300.0F, 1.5F, 305.0F});
    put(Shape::Box, {0.2F, 3.0F, 10.0F}, {295.0F, 1.5F, 300.0F});
    put(Shape::Box, {0.2F, 3.0F, 10.0F}, {305.0F, 1.5F, 300.0F});
    const avatar::Vector3 inside{300, 0, 300};
    EXPECT_EQ(go({300, 3, 294}, inside, 9.0F), Way::Free) << "it has no roof yet";
    put(Shape::Box, {10.4F, 0.2F, 10.4F}, {300.0F, 3.1F, 300.0F});
    for (const auto seconds : {0.03F, 1.0F, 9.0F}) {
        EXPECT_EQ(go({300, 0, 290}, inside, seconds), Way::Through);
        EXPECT_EQ(go({300, 3.2F, 300}, inside, seconds), Way::Through) << "from the roof";
        EXPECT_EQ(go({290, 0, 300}, {310, 0, 300}, seconds),
                  seconds > 1.5F ? Way::Free : Way::Through) << "around the house";
    }
}

TEST_F(ThingWallsTest, EachShapeIsAsItLooks) {
    const auto passes = [&](float x, float z) { return go({x, 0, z - 8.0F}, {x, 0, z + 8.0F}); };
    put(Shape::Cylinder, {40.0F, 4.0F, 40.0F}, {300.0F, 2.0F, 300.0F});
    EXPECT_EQ(go({300, 0, 279}, {300, 0, 321}), Way::Through);
    EXPECT_EQ(go({281, 0, 281}, {282, 0, 280}), Way::Free) << "beside the round side";
    put(Shape::Ramp, {20.0F, 4.0F, 8.0F}, {400.0F, 2.0F, 300.0F});
    EXPECT_EQ(passes(400.0F, 300.0F), Way::Through) << "from the low side to behind it";
    EXPECT_EQ(go({400, 0, 295}, {400, 3, 302}), Way::Free) << "up the ramp";
}

TEST_F(ThingWallsTest, WhoeverHasTheUsualAppIsNeverRefused) {
    std::mt19937 random{7};
    std::uniform_real_distribution<float> part{0.0F, 1.0F};
    physics::Catalogue catalogue;
    loose::PlacedShapes::add_to(catalogue);
    physics::WorldState world{std::move(catalogue), physics::Settings{}};
    loose::PlacedShapes shapes;
    constexpr float kSide = 60.0F;
    for (std::uint32_t i = 0; i < 260; ++i) {
        const auto shape = static_cast<Shape>(1 + i % 5);
        const bool is_wall = i % 2 == 0;
        const auto wide = 0.3F + 4.0F * part(random);
        const auto deep = is_wall ? 0.1F : 0.5F * wide;
        const auto high = 0.2F + 3.0F * part(random);
        const auto size = fitted(shape, {.x = static_cast<std::int32_t>(1'000 * wide),
                                         .y = static_cast<std::int32_t>(1'000 * high),
                                         .z = static_cast<std::int32_t>(1'000 * deep)});
        const auto metres = size.metres();
        const auto above = i % 7 == 0 ? 2.0F * part(random) : 0.0F;
        const auto& thing = put(shape, metres,
                                {300.0F + kSide * part(random), above + 0.5F * metres.y,
                                 300.0F + kSide * part(random)},
                                2.0F * std::numbers::pi_v<float> * part(random));
        const auto solid = shapes.solid(world, thing.form);
        ASSERT_TRUE(solid);
        const auto turn = thing.pose.turn.rotation();
        const auto middle = thing.pose.place.metres() - avatar::Vector3{300.0F, kLand, 300.0F};
        ASSERT_EQ(world.put(solid->at({.body = physics::BodyId{i},
                                       .kind = loose::PlacedShapes::kBuilt},
                                      HonestWalker::in_physics(middle),
                                      {turn.x, turn.y, turn.z, turn.w})),
                  physics::Refusal::None);
    }
    std::size_t asked = 0;
    std::size_t refused = 0;
    std::size_t inside = 0;
    for (int who = 0; who < 200; ++who) {
        HonestWalker walker{world, {kSide * part(random), 5.0F, kSide * part(random)}};
        const auto speed = who % 2 == 0 ? 1.8F : 5.2F;
        const auto lost = 0.8F * part(random);
        walker.step(random, speed);
        auto told = walker.feet();
        int silent = 0;
        for (int i = 0; i < 1'200; ++i) {
            walker.step(random, speed);
            ++silent;
            if (part(random) < lost) {
                continue;
            }
            const avatar::Vector3 corner{300.0F, 0.0F, 300.0F};
            const auto way = go(told + corner, walker.feet() + corner,
                                static_cast<float>(silent) / 30.0F);
            ++asked;
            refused += way == Way::Through ? 1 : 0;
            inside += way == Way::Inside ? 1 : 0;
            if (way == Way::Through && refused < 10) {
                ADD_FAILURE() << "from " << told.x << ' ' << told.y << ' ' << told.z << " to "
                              << walker.feet().x << ' ' << walker.feet().y << ' '
                              << walker.feet().z << " after " << silent;
            }
            told = way == Way::Inside ? told : walker.feet();
            silent = 0;
        }
    }
    EXPECT_GT(asked, 100'000U);
    EXPECT_EQ(refused, 0U) << "of " << asked;
    EXPECT_LT(inside, asked / 100);
}

}  // namespace
}  // namespace vw::server
