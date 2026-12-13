#include "../Scene/SceneFixture.hpp"

#include <VWClientCore/Things/ShapeMesh.hpp>
#include <VWClientCore/Things/ThingScene.hpp>

#include <memory>
#include <utility>

namespace vw::client {
namespace {

using things::Shape;
using things::Thing;

class ThingSceneTest : public SceneFixture {
protected:
    static constexpr land::CityPlace kCity{.x = 3, .z = -4};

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
    /// From there in the city, to the north.
    Instances look_from(const wire::Vec3& place) {
        scene_.follow(moment_, {kCity.x, kCity.z, place});
        return look();
    }

    ThingScene scene_{list_};
    ThingsMoment moment_;
};

TEST_F(ThingSceneTest, WhatIsBuiltIsDrawnWhereItStands) {
    auto turned = thing(1, {700.5F, 3, 600});
    turned.pose.turn = things::ThingTurn::about_up(1.0F);
    build({turned});
    const auto seen = look_from({700, 2, 610});
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_EQ(seen[0].place, (avatar::Vector3{0.5F, 1, -10}));
    EXPECT_EQ(seen[0].size, (avatar::Vector3{2, 2, 2}));
    EXPECT_EQ(seen[0].turn, turned.pose.turn.rotation());
    EXPECT_EQ(seen[0].record, static_cast<std::uint32_t>(things::Material::Wood));
    EXPECT_EQ(seen[0].color, 0x12'34'56U);
}

TEST_F(ThingSceneTest, EachShapeIsAGroupOfItsOwn) {
    build({thing(1, {500, 2, 480}), thing(2, {502, 2, 480}, Shape::Ball),
           thing(3, {498, 2, 480}, Shape::Ramp), thing(4, {500, 2, 470}, Shape::Ball)});
    EXPECT_EQ(look_from({500, 2, 490}).size(), 4U);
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
    (void)look_from({500, 2, 490});
    ASSERT_EQ(scene_.take_unknown(), std::vector{*chair.form.model});
    EXPECT_TRUE(scene_.take_unknown().empty());
    ASSERT_EQ(list_.groups().size(), 1U);
    EXPECT_EQ(scene_.shape_of(list_.groups()[0].model)->shape, Shape::Box);
    const auto model = list_.models().add({});
    scene_.show(*chair.form.model, model);
    EXPECT_EQ(look_from({500, 2, 490}).size(), 2U);
    ASSERT_EQ(list_.groups().size(), 1U);
    EXPECT_EQ(list_.groups()[0].model, model);
    EXPECT_EQ(list_.groups()[0].count, 2U);
    EXPECT_TRUE(scene_.take_unknown().empty());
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
        const auto seen = look_from({500, 2, 490});
        ASSERT_EQ(seen.size(), 2U);
        EXPECT_EQ(std::max(seen[0].place.x, seen[1].place.x), 3.0F);
        // The server says something new of the square meanwhile.
        build({thing(1, {500, 2, 480}), thing(2, {502, 2, 480})});
    }
    moment_.own[0].thing.pose.place = things::ThingPlace::at({504, 2, 481});
    const auto moved = look_from({500, 2, 490});
    EXPECT_EQ(std::max(moved[0].place.x, moved[1].place.x), 4.0F);
    moment_.hidden.clear();
    moment_.own.clear();
    const auto put_back = look_from({500, 2, 490});
    ASSERT_EQ(put_back.size(), 2U);
    EXPECT_EQ(std::max(put_back[0].place.x, put_back[1].place.x), 2.0F);
}

TEST_F(ThingSceneTest, AMovedSceneShowsEverythingWhereItWas) {
    build({thing(1, {500, 2, 480})});
    moment_.own = {{kCity, thing(2, {502, 2, 480})}};
    (void)look_from({500, 2, 490});
    const auto seen = look_from({499, 2, 512});
    ASSERT_EQ(seen.size(), 2U);
    EXPECT_EQ(std::min(seen[0].place.x, seen[1].place.x), 1.0F);
    EXPECT_EQ(std::max(seen[0].place.x, seen[1].place.x), 3.0F);
    EXPECT_EQ(seen[0].place.z, -32.0F);
    EXPECT_EQ(seen[1].place.z, -32.0F);
}

TEST_F(ThingSceneTest, SquaresThatTheServerForgetsAreGone) {
    build({thing(1, {500, 2, 480})});
    EXPECT_EQ(look_from({500, 2, 490}).size(), 1U);
    moment_.squares.clear();
    EXPECT_TRUE(look_from({500, 2, 490}).empty());
    build({thing(5, {500, 2, 470})});
    EXPECT_EQ(look_from({500, 2, 490}).size(), 1U);
}

}  // namespace
}  // namespace vw::client
