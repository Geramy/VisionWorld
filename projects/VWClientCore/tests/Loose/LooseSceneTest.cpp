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
         .turn = physics::Turn{}},
        {.thing = physics::BodyId{11},
         .kind = loose::LooseCatalogue::number(loose::LooseKind::Crate),
         .place = frame.at({-2.0, 1.5, -6.0}),
         .turn = physics::Turn{}}};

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
         .turn = physics::Turn{}}};

    loose_scene_.follow(one, world_scene_);
    ASSERT_EQ(look(view({0, 2, 0})).size(), 1U);

    loose_scene_.follow({}, world_scene_);
    EXPECT_TRUE(look(view({0, 2, 0})).empty());
}

}  // namespace
}  // namespace vw::client
