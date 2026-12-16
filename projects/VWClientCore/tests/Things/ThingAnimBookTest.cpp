#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/Things/PartHandControl.hpp>
#include <VWClientCore/Things/SeatedPose.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWLoose/Things/ModelMeshRay.hpp>
#include <VWPhysics/Shapes/MeshBvhMaker.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include "../World/Cities.hpp"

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

TEST(ThingAnimBookTest, PhysicalHeadsetHandGrabsJoystickAndSeatedPoseTracksFlyingHeli) {
    const land::CityPlace city = kCities.at(0, 0);
    const things::CityFrame city_frame{city};
    const Scene scene{city_frame.world(things::ThingPlace::at({0.0F, 0.0F, 0.0F}))};

    constexpr ThingId kHeli{88};
    const std::array<std::uint8_t, 32> file_id{9};
    things::Thing heli{};
    heli.id = kHeli;
    heli.hold = things::Hold::Loose;
    heli.pose.place = things::ThingPlace::at({0.0F, 2.0F, 0.0F});
    heli.form.size = {10'000, 4'000, 10'000};
    heli.form.model = things::ModelForm{.file = file_id, .bytes = 100, .triangles = 12, .made = heli.form.size};

    ThingsMoment moment{};
    moment.own = {CityThing{city, heli}};

    loose::ModelMeshBank bank;
    auto entry = std::make_shared<loose::ModelMeshEntry>();
    entry->parts.push_back({.name = "CyclicStick", .pivot = {0.0F, 0.0F, 0.0F}});
    bank.put_entry(file_id, std::move(entry));

    ThingAnimBook anims;
    things::ThingAnimState st{};
    st.thing = kHeli;
    st.seats.push_back({.id = "pilot", .ox = 0.0F, .oy = 0.0F, .oz = 1.0F, .yaw_deg = 180.0F,
                        .occupant = PlayerId{5}});
    st.controls.push_back({.part_id = 1, .mode = things::PartControlMode::Joystick,
                           .min_x = -25.0F, .max_x = 25.0F, .min_y = -25.0F, .max_y = 25.0F, .reach = 0.8F});
    anims.apply(st, 1.0);

    // 1. Seated pose follows the flying Loose body 15 m up in the sky!
    const auto heli_world = city_frame.world(things::ThingPlace::at({0.0F, 15.0F, 0.0F}));
    const ShownThing flying{.thing = *loose::body_id_of(kHeli),
                            .kind = loose::LooseCatalogue::number(loose::LooseKind::Placed),
                            .place = place_of(heli_world),
                            .turn = FrameTurn::of(city_frame.axes()), .holder = {}};
    const std::array<ShownThing, 1> loose_span{flying};
    const auto seat_pose = find_seated_pose(PlayerId{5}, anims, moment, scene, loose_span);
    ASSERT_TRUE(seat_pose.has_value());
    EXPECT_EQ(seat_pose->thing, kHeli);
    EXPECT_NEAR(seat_pose->y, 15.0F, 0.2F);

    class FlatGround : public IGround<FlatGround> {
        friend IGround<FlatGround>;
        [[nodiscard]] GroundPoint do_at(float, float) const { return {}; }
        [[nodiscard]] float do_sea_level() const { return -100.0F; }
    };
    FlatGround ground;
    Walker<FlatGround> walker{ground};
    walker.sit_at(PlayerStance{}, seat_pose->x, seat_pose->y, seat_pose->z, 0.0F, seat_pose->yaw);
    EXPECT_NEAR(walker.room().height(), seat_pose->y - 0.45F, 0.05F);
    EXPECT_NEAR(walker.metres_above_land(), seat_pose->y, 0.2F);

    // 2. Physical right Vision Pro hand pinches right at the CyclicStick pivot and moves right (+X).
    PartHandControl hand_ctrl;
    std::vector<things::ThingClick> sent;
    RoomPlacement room;
    room.set_height(15.0F);
    HandPlaces hands{};
    hands.right = wire::Vec3{0.0F, 0.0F, 0.0F};
    PinchClaims claims;
    claims.update({.walking = {}, .other = Pinch{.number = 7, .hand = Hand::Right}});
    hand_ctrl.update(claims, &hands, room, scene, moment, loose_span, &bank, anims, false, 1.0F / 60.0F,
                     [&](things::ThingClick c) { sent.push_back(std::move(c)); });
    EXPECT_TRUE(hand_ctrl.is_holding());
    ASSERT_EQ(sent.size(), 1U);
    EXPECT_EQ(sent[0].action, "control");
    EXPECT_EQ(sent[0].part_name, "CyclicStick");

    // Move physical hand 0.14 m along +X (full roll right) -> emits value_x ~= +1.0 and sets local override!
    hands.right = wire::Vec3{0.14F, 0.0F, 0.0F};
    claims.update({.walking = {}, .other = Pinch{.number = 7, .hand = Hand::Right}});
    hand_ctrl.update(claims, &hands, room, scene, moment, loose_span, &bank, anims, false, 0.05F,
                     [&](things::ThingClick c) { sent.push_back(std::move(c)); });
    ASSERT_GE(sent.size(), 2U);
    EXPECT_NEAR(sent.back().value_x, 1.0F, 0.1F);

    // Release pinch -> emits "control_end" recentered to (0, 0).
    claims.update({});
    hand_ctrl.update(claims, &hands, room, scene, moment, loose_span, &bank, anims, false, 0.05F,
                     [&](things::ThingClick c) { sent.push_back(std::move(c)); });
    EXPECT_FALSE(hand_ctrl.is_holding());
    EXPECT_EQ(sent.back().action, "control_end");
    EXPECT_FLOAT_EQ(sent.back().value_x, 0.0F);
}

}  // namespace
}  // namespace vw::client
