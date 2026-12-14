#include "../Scene/SceneFixture.hpp"

#include <VWClientCore/Loose/LooseScene.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>
#include <vector>

namespace vw::client {
namespace {

constexpr float kNear = 0.002F;

class LooseSceneTest : public SceneFixture {
protected:
    Scene world_scene_{position_of(globe::Place::above({0.0, 0.0, 1.0}, 0.0))};
    ThingScene thing_scene_{list_};
    LooseScene loose_scene_{list_, thing_scene_};
};

TEST_F(LooseSceneTest, DrawsLooseBallsAndCratesAtTheirPhysicsPoses) {
    const auto& frame = world_scene_.frame();
    const std::vector<ShownThing> loose{
        {.thing = physics::BodyId{10},
         .kind = loose::LooseCatalogue::number(loose::LooseKind::Ball),
         .place = frame.at({1.0, 2.0, -5.0}),
         .turn = physics::Turn{},
         .holder = std::nullopt},
        {.thing = physics::BodyId{11},
         .kind = loose::LooseCatalogue::number(loose::LooseKind::Crate),
         .place = frame.at({-2.0, 1.5, -6.0}),
         .turn = physics::Turn{},
         .holder = std::nullopt}};

    loose_scene_.follow(loose, world_scene_);
    const auto seen = look(view({0, 2, 0}));
    ASSERT_EQ(seen.size(), 2U);
    EXPECT_EQ(list_.groups().size(), 2U);

    bool saw_ball = false;
    bool saw_crate = false;
    for (const auto& inst : seen) {
        if (std::abs(inst.place.x - 1.0F) < kNear) {
            saw_ball = true;
            EXPECT_NEAR(inst.place.y, 2.0F, kNear);
            EXPECT_NEAR(inst.place.z, -5.0F, kNear);
            EXPECT_NEAR(inst.size.x, 0.22F, kNear);
            EXPECT_EQ(inst.record, static_cast<std::uint32_t>(things::Material::Rubber));
        } else if (std::abs(inst.place.x + 2.0F) < kNear) {
            saw_crate = true;
            EXPECT_NEAR(inst.place.y, 1.5F, kNear);
            EXPECT_NEAR(inst.place.z, -6.0F, kNear);
            EXPECT_NEAR(inst.size.x, 0.40F, kNear);
            EXPECT_EQ(inst.record, static_cast<std::uint32_t>(things::Material::Wood));
        }
    }
    EXPECT_TRUE(saw_ball);
    EXPECT_TRUE(saw_crate);
}

TEST_F(LooseSceneTest, ClearsLooseThingsWhenGone) {
    const auto& frame = world_scene_.frame();
    const std::vector<ShownThing> one{
        {.thing = physics::BodyId{10},
         .kind = loose::LooseCatalogue::number(loose::LooseKind::Ball),
         .place = frame.at({0.0, 2.0, -5.0}),
         .turn = physics::Turn{},
         .holder = std::nullopt}};

    loose_scene_.follow(one, world_scene_);
    ASSERT_EQ(look(view({0, 2, 0})).size(), 1U);

    loose_scene_.follow({}, world_scene_);
    EXPECT_TRUE(look(view({0, 2, 0})).empty());
}

TEST_F(LooseSceneTest, DrawsPhysicalPlacedThingUsingItsBuiltForm) {
    const auto& frame = world_scene_.frame();
    const auto city = land::CityPlace::facing_north(position_of(frame.origin()));
    things::Thing placed{.id = ThingId{42},
                         .form = {.shape = things::Shape::Ramp,
                                  .material = things::Material::Metal,
                                  .color = 0x3B'6F'D4,
                                  .size = {1'200, 800, 2'400}},
                         .pose = {.place = things::ThingPlace::at({10.0F, 1.0F, 10.0F})},
                         .hold = things::Hold::Loose};
    ThingsMoment built;
    const auto sq = things::ThingSquare::containing(city, placed.pose.place);
    built.squares[sq] = std::make_shared<const std::vector<things::Thing>>(std::vector{placed});

    const std::vector<ShownThing> loose{
        {.thing = physics::BodyId{42},
         .kind = loose::LooseCatalogue::number(loose::LooseKind::Placed),
         .place = frame.at({2.0, 3.0, -7.0}),
         .turn = physics::Turn{},
         .holder = std::nullopt}};
    loose_scene_.follow(loose, world_scene_, &built);
    const auto seen = look(view({0, 2, 0}));
    ASSERT_EQ(seen.size(), 1U);
    EXPECT_NEAR(seen[0].place.x, 2.0F, kNear);
    EXPECT_NEAR(seen[0].place.y, 3.0F, kNear);
    EXPECT_NEAR(seen[0].place.z, -7.0F, kNear);
    EXPECT_NEAR(seen[0].size.x, 1.2F, kNear);
    EXPECT_NEAR(seen[0].size.z, 2.4F, kNear);
    EXPECT_EQ(seen[0].record, static_cast<std::uint32_t>(things::Material::Metal));
    EXPECT_EQ(seen[0].color, 0x3B'6F'D4U);
    EXPECT_EQ(thing_scene_.shape_of(list_.groups()[0].model)->shape, things::Shape::Ramp);
}

}  // namespace
}  // namespace vw::client
