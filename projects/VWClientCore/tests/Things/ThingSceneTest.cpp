#include "../Scene/SceneFixture.hpp"
#include "../World/Cities.hpp"

#include <VWClientCore/Things/ShapeMesh.hpp>
#include <VWClientCore/Things/ThingScene.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <utility>

namespace vw::client {
namespace {

using things::Shape;
using things::Thing;

constexpr float kNear = 0.001F;
/// So far is the level of a city from that of the sea.
constexpr float kBent = 0.1F;

class ThingSceneTest : public SceneFixture {
protected:
    static inline const land::CityPlace kCity = kCities.at(3, -4);

    static Thing thing(std::uint64_t id, const avatar::Vector3& place, Shape shape = Shape::Box) {
        return {.id = ThingId{id},
                .form = {.shape = shape,
                         .material = things::Material::Wood,
                         .color = 0x12'34'56,
                         .size = things::ThingSize::cube(2'000)},
                .pose = {.place = things::ThingPlace::at(place)}};
    }
    void build(std::vector<Thing> things) {
        const auto square = things::ThingSquare::containing(kCity, things.front().pose.place);
        moment_.squares[square] = std::make_shared<const std::vector<Thing>>(std::move(things));
    }
    /// From 2 m above there in the city, along its -z.
    Instances look_from(float x, float z) {
        const things::CityFrame city{kCity};
        const auto middle = Scene{city.on_ground(512, 512)};
        scene_.follow(moment_, middle.moved_to(city.on_ground(x, z)));
        return look(view({0, 2, 0}));
    }
    static float furthest_right(const Instances& seen) {
        return std::ranges::max(seen, {}, [](const auto& one) { return one.place.x; }).place.x;
    }
    static float furthest_left(const Instances& seen) {
        return std::ranges::min(seen, {}, [](const auto& one) { return one.place.x; }).place.x;
    }

    ThingScene scene_{list_};
    ThingsMoment moment_;
};

TEST_F(ThingSceneTest, WhatIsBuiltIsDrawnWhereItStands) {
    auto turned = thing(1, {700.5F, 3, 600});
    turned.pose.turn = things::ThingTurn::about_up(1.0F);
    build({turned});
    const auto seen = look_from(700, 610);
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_NEAR(seen[0].place.x, 0.5F, kNear);
    EXPECT_NEAR(seen[0].place.y, 3.0F, kBent);
    EXPECT_NEAR(seen[0].place.z, -10.0F, kNear);
    EXPECT_EQ(seen[0].size, (avatar::Vector3{2, 2, 2}));
    const auto turn = turned.pose.turn.rotation();
    EXPECT_NEAR(seen[0].turn.y, turn.y, kNear);
    EXPECT_NEAR(seen[0].turn.w, turn.w, kNear);
    EXPECT_EQ(seen[0].record, static_cast<std::uint32_t>(things::Material::Wood));
    EXPECT_EQ(seen[0].color, 0x12'34'56U);
}

TEST_F(ThingSceneTest, EachShapeIsAGroupOfItsOwn) {
    build({thing(1, {500, 2, 480}), thing(2, {502, 2, 480}, Shape::Ball),
           thing(3, {498, 2, 480}, Shape::Ramp), thing(4, {500, 2, 470}, Shape::Ball)});
    EXPECT_EQ(look_from(500, 490).size(), 4U);
    ASSERT_EQ(list_.groups().size(), 3U);
    EXPECT_EQ(scene_.shape_of(list_.groups()[0].model)->shape, Shape::Box);
    EXPECT_EQ(scene_.shape_of(list_.groups()[1].model)->shape, Shape::Ball);
    EXPECT_EQ(list_.groups()[1].count, 2U);
    EXPECT_EQ(scene_.shape_of(list_.groups()[2].model)->shape, Shape::Ramp);
    EXPECT_EQ(scene_.shape_of(99), nullptr);
}

TEST_F(ThingSceneTest, ABoxStandsForAModelUntilItIsThere) {
    auto chair = thing(1, {500, 2, 480});
    chair.form.model = things::ModelForm{.file = {7}, .bytes = 10, .triangles = 12, .made = chair.form.size};
    auto held = chair;
    held.id = ThingId{2};
    build({chair});
    moment_.own = {{kCity, held}};
    (void)look_from(500, 490);
    ASSERT_EQ(scene_.take_unknown(), std::vector{*chair.form.model});
    EXPECT_TRUE(scene_.take_unknown().empty());
    ASSERT_EQ(list_.groups().size(), 1U);
    EXPECT_EQ(scene_.shape_of(list_.groups()[0].model)->shape, Shape::Box);
    const auto model = list_.models().add({});
    scene_.show(*chair.form.model, model);
    EXPECT_EQ(look_from(500, 490).size(), 2U);
    ASSERT_EQ(list_.groups().size(), 1U);
    EXPECT_EQ(list_.groups()[0].model, model);
    EXPECT_EQ(list_.groups()[0].count, 2U);
    EXPECT_TRUE(scene_.take_unknown().empty());
}

TEST_F(ThingSceneTest, AModelThatNothingHasAnyMoreGoesAfterAWhile) {
    using namespace std::chrono_literals;
    constexpr TimePoint kStart{};
    auto chair = thing(1, {500, 2, 480});
    chair.form.model = things::ModelForm{.file = {7}, .bytes = 10, .triangles = 12, .made = chair.form.size};
    build({chair});
    (void)look_from(500, 490);
    ASSERT_EQ(scene_.take_unknown().size(), 1U);
    EXPECT_TRUE(scene_.let_go(kStart).empty()) << "still on its way";
    const auto model = list_.models().add({});
    scene_.show(*chair.form.model, model);
    (void)look_from(500, 490);
    EXPECT_TRUE(scene_.let_go(kStart + 1h).empty()) << "it stands there, however long";
    moment_.squares.clear();
    (void)look_from(500, 490);
    EXPECT_TRUE(scene_.let_go(kStart + 1h + LastUse::kKept - 1s).empty());
    EXPECT_EQ(scene_.let_go(kStart + 1h + LastUse::kKept + 10s), std::vector{*chair.form.model});
    EXPECT_TRUE(scene_.let_go(kStart + 2h).empty()) << "only once";
    build({chair});
    (void)look_from(500, 490);
    ASSERT_EQ(list_.groups().size(), 1U);
    EXPECT_EQ(scene_.shape_of(list_.groups()[0].model)->shape, Shape::Box);
    EXPECT_EQ(scene_.take_unknown(), std::vector{*chair.form.model}) << "whoever comes back needs it again";
}

TEST_F(ThingSceneTest, OnlyRoundShapesHaveSeveralLevels) {
    const auto levels = [&](std::size_t shape) {
        return list_.models().at(static_cast<std::uint32_t>(shape)).levels;
    };
    EXPECT_EQ(levels(0), 1U);
    EXPECT_EQ(levels(1), ShapeMesh::kLevels);
    EXPECT_EQ(levels(2), ShapeMesh::kLevels);
    EXPECT_EQ(levels(3), ShapeMesh::kLevels);
    EXPECT_EQ(levels(4), 1U);
}

TEST_F(ThingSceneTest, AThingInTheHandIsDrawnOnlyThere) {
    build({thing(1, {500, 2, 480}), thing(2, {502, 2, 480})});
    moment_.hidden = {ThingId{2}};
    moment_.own = {{kCity, thing(2, {503, 2, 481})}};
    for (int i = 0; i < 2; ++i) {
        const auto seen = look_from(500, 490);
        ASSERT_EQ(seen.size(), 2U);
        EXPECT_NEAR(furthest_right(seen), 3.0F, kNear);
        // The server says something new of the square meanwhile.
        build({thing(1, {500, 2, 480}), thing(2, {502, 2, 480})});
    }
    moment_.own[0].thing.pose.place = things::ThingPlace::at({504, 2, 481});
    const auto moved = look_from(500, 490);
    EXPECT_NEAR(furthest_right(moved), 4.0F, kNear);
    moment_.hidden.clear();
    moment_.own.clear();
    const auto put_back = look_from(500, 490);
    ASSERT_EQ(put_back.size(), 2U);
    EXPECT_NEAR(furthest_right(put_back), 2.0F, kNear);
}

TEST_F(ThingSceneTest, AMovedSceneShowsEverythingWhereItWas) {
    build({thing(1, {500, 2, 480})});
    moment_.own = {{kCity, thing(2, {502, 2, 480})}};
    (void)look_from(500, 490);
    const auto seen = look_from(499, 512);
    ASSERT_EQ(seen.size(), 2U);
    EXPECT_NEAR(furthest_left(seen), 1.0F, kNear);
    EXPECT_NEAR(furthest_right(seen), 3.0F, kNear);
    EXPECT_NEAR(seen[0].place.z, -32.0F, kNear);
    EXPECT_NEAR(seen[1].place.z, -32.0F, kNear);
}

TEST_F(ThingSceneTest, CitiesOnTheOtherSideOfThePlanetStandUprightForWhoeverIsThere) {
    const auto far = land::CityPlace::facing_north(position_of(globe::Place::above({0.48, -0.8, 0.36}, 0.0)));
    const things::CityFrame city{far};
    const auto placed = thing(1, {512, 2, 480});
    moment_.squares[things::ThingSquare::containing(far, placed.pose.place)] =
        std::make_shared<const std::vector<Thing>>(std::vector{placed});
    scene_.follow(moment_, Scene{city.on_ground(512, 490)});
    const auto seen = look(view({0, 2, 0}));
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_NEAR(seen[0].place.y, 2.0F, kBent);
    EXPECT_NEAR(seen[0].place.z, -10.0F, kNear);
    EXPECT_NEAR(std::abs(seen[0].turn.w), 1.0F, kNear);
}

TEST_F(ThingSceneTest, SquaresThatTheServerForgetsAreGone) {
    build({thing(1, {500, 2, 480})});
    EXPECT_EQ(look_from(500, 490).size(), 1U);
    moment_.squares.clear();
    EXPECT_TRUE(look_from(500, 490).empty());
    build({thing(5, {500, 2, 470})});
    EXPECT_EQ(look_from(500, 490).size(), 1U);
}

TEST_F(ThingSceneTest, LooseThingsAreHiddenStaticallyWhilePhantomThingsAreDrawn) {
    auto loose_box = thing(1, {500, 2, 480});
    loose_box.hold = things::Hold::Loose;
    auto phantom_box = thing(2, {503, 2, 480});
    phantom_box.hold = things::Hold::Phantom;
    build({loose_box, phantom_box});
    const auto seen = look_from(500, 490);
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_NEAR(seen[0].place.x, 3.0F, kNear);
}

}  // namespace
}  // namespace vw::client
