#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWLoose/Things/ModelMeshRay.hpp>
#include <VWPhysics/Shapes/MeshBvhMaker.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

TEST(ThingAnimBookTest, EvaluatesKeyframeRotationAndProceduralOverride) {
    loose::ModelMeshEntry mesh;
    mesh.parts.push_back({.name = "CabinDoor", .pivot = {0.4F, 0.0F, -0.2F}});
    mesh.parts.push_back({.name = "CyclicStick", .pivot = {0.0F, -0.3F, -0.3F}});

    const float half90 = std::numbers::pi_v<float> * 0.25F;
    loose::ModelAnimClip open_door;
    open_door.name = "OpenDoor";
    open_door.duration = 1.0F;
    open_door.tracks.push_back({.part = 1,
                                .times = {0.0F, 1.0F},
                                .translations = {},
                                .rotations = {{0.0F, 0.0F, 0.0F, 1.0F},
                                              {0.0F, std::sin(half90), 0.0F, std::cos(half90)}}});
    mesh.animations.push_back(std::move(open_door));

    ThingAnimBook book;
    constexpr ThingId kHeli{77};
    things::ThingAnimState st{};
    st.thing = kHeli;
    st.disabled_parts_mask = 1ULL << 1U;
    st.server_time = 10.0F;
    st.animations.push_back({.name = "OpenDoor", .started_at = 10.0F, .speed = 1.0F, .loop = false});
    st.overrides.push_back({.part_id = 2, .px = 0.0F, .py = 0.0F, .pz = 0.0F, .rx = -15.0F, .ry = 0.0F, .rz = 0.0F});
    book.apply(st, 100.0);

    EXPECT_EQ(book.disabled_parts_mask(kHeli), 1ULL << 1U);
    EXPECT_EQ(book.mask_revision(), 1U);

    std::vector<ThingAnimBook::EvaluatedPose> poses;
    ASSERT_TRUE(book.evaluate(kHeli, mesh, {4.0F, 3.0F, 8.0F}, 100.5, poses));
    ASSERT_EQ(poses.size(), 2U);
    // At t = 0.5s, door is rotated 45 deg around Y (sin(22.5 deg) ~= 0.3827).
    EXPECT_NEAR(poses[0].turn.y, std::sin(std::numbers::pi_v<float> * 0.125F), 0.02F);
    // CyclicStick override tilted -15 deg around X.
    EXPECT_NEAR(poses[1].turn.x, std::sin(-7.5F * std::numbers::pi_v<float> / 180.0F), 0.02F);
}

TEST(ThingAnimBookTest, RayIdentifiesHitPartIdAndSkipsDisabledDoorPart) {
    loose::ModelMeshEntry entry;
    entry.parts.push_back({.name = "CabinDoor", .pivot = {}});
    entry.parts.push_back({.name = "CyclicStick", .pivot = {}});
    // Part 1 ("CabinDoor"): quad at z = +0.5; Part 2 ("CyclicStick"): quad at z = -0.5.
    entry.points = {
        {-0.4F, -0.4F, 0.5F}, {0.4F, -0.4F, 0.5F}, {0.4F, 0.4F, 0.5F}, {-0.4F, 0.4F, 0.5F},
        {-0.4F, -0.4F, -0.5F}, {0.4F, -0.4F, -0.5F}, {0.4F, 0.4F, -0.5F}, {-0.4F, 0.4F, -0.5F},
    };
    entry.indices = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
    entry.tri_parts = {1, 1, 2, 2};
    ASSERT_EQ(physics::MeshBvhMaker::build(entry.points, entry.indices, entry.nodes, entry.triangles,
                                           entry.header, entry.tri_parts),
              physics::Refusal::None);

    things::Thing thing{};
    thing.form.size = things::ThingSize::cube(2000);  // 2 m cube
    // Ray from z = +2 m toward z = -2 m hits CabinDoor (part 1) first when door is solid.
    const auto hit_closed = loose::ray_hits_model_mesh(entry, thing, {0.0F, 0.0F, 2.0F}, {0.0F, 0.0F, -4.0F}, 0U);
    ASSERT_TRUE(hit_closed.has_value());
    EXPECT_EQ(hit_closed->part_id, 1U);
    EXPECT_EQ(entry.part_name(hit_closed->part_id), "CabinDoor");

    // When CabinDoor (bit 1) is disabled/open, ray passes straight through to CyclicStick (part 2)!
    const auto hit_open = loose::ray_hits_model_mesh(entry, thing, {0.0F, 0.0F, 2.0F}, {0.0F, 0.0F, -4.0F}, 1ULL << 1U);
    ASSERT_TRUE(hit_open.has_value());
    EXPECT_EQ(hit_open->part_id, 2U);
    EXPECT_EQ(entry.part_name(hit_open->part_id), "CyclicStick");
}

}  // namespace
}  // namespace vw::client
