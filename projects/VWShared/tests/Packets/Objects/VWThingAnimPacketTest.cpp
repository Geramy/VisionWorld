#include <VWShared/Packets/Objects/VWThingAnimPacket.hpp>
#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

TEST(VWThingAnimPacketTest, ClickPacketRoundTripsPartIdAndName) {
    const things::ThingClick click{.thing = ThingId{42}, .part_id = 2, .part_name = "CabinDoor"};
    const auto frame = VWThingClickPacket{click}.to_frame();
    EXPECT_EQ(frame.front(), static_cast<std::byte>(PacketId::ThingClick));
    const auto parsed = VWThingClickPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->click(), click);
}

TEST(VWThingAnimPacketTest, ClickPacketRejectsOversizedPartName) {
    const things::ThingClick bad{.thing = ThingId{1},
                                 .part_id = 1,
                                 .part_name = std::string(things::kMaxPartNameBytes + 1, 'x')};
    const auto frame = VWThingClickPacket{bad}.to_frame();
    EXPECT_FALSE(VWThingClickPacket::parse(ByteView{frame}.subspan(1)).has_value());
}

TEST(VWThingAnimPacketTest, AnimPacketRoundTripsClipsOverridesAndSolidMask) {
    things::ThingAnimState st{};
    st.thing = ThingId{99};
    st.disabled_parts_mask = 1ULL << 1U;
    st.server_time = 12.5F;
    st.animations.push_back({.name = "OpenDoor", .started_at = 11.2F, .speed = 1.0F, .loop = false});
    st.animations.push_back({.name = "SpinRotors", .started_at = 10.0F, .speed = 3.0F, .loop = true});
    st.overrides.push_back({.part_id = 3, .px = 0.0F, .py = 0.05F, .pz = 0.0F, .rx = -15.0F, .ry = 0.0F, .rz = 8.0F});
    const auto frame = VWThingAnimPacket{st}.to_frame();
    EXPECT_EQ(frame.front(), static_cast<std::byte>(PacketId::ThingAnim));
    const auto parsed = VWThingAnimPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->state(), st);
}

TEST(VWThingAnimPacketTest, ClickPacketRoundTripsMenuActionAndControlValues) {
    const things::ThingClick click{.thing = ThingId{42},
                                   .part_id = 3,
                                   .part_name = "CyclicStick",
                                   .action = "control",
                                   .value_x = 0.65F,
                                   .value_y = -0.40F};
    const auto frame = VWThingClickPacket{click}.to_frame();
    const auto parsed = VWThingClickPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->click(), click);
}

TEST(VWThingAnimPacketTest, AnimPacketRoundTripsMenusSeatsAndControls) {
    things::ThingAnimState st{};
    st.thing = ThingId{101};
    st.server_time = 4.25F;
    st.menu_options.push_back({.id = "sit", .label = "Sit", .symbol = "chair"});
    st.menu_options.push_back({.id = "engine", .label = "Start Engine", .symbol = "fan.fill"});
    st.seats.push_back({.id = "pilot", .ox = 0.79F, .oy = -1.78F, .oz = 3.65F, .yaw_deg = 180.0F,
                        .occupant = PlayerId{7}});
    st.seats.push_back({.id = "copilot", .ox = -0.15F, .oy = -1.78F, .oz = 3.65F, .yaw_deg = 180.0F,
                        .occupant = PlayerId{0}});
    st.controls.push_back({.part_id = 3, .mode = things::PartControlMode::Joystick,
                           .min_x = -25.0F, .max_x = 25.0F, .min_y = -25.0F, .max_y = 25.0F, .reach = 0.95F});
    const auto frame = VWThingAnimPacket{st}.to_frame();
    const auto parsed = VWThingAnimPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->state(), st);
}

}  // namespace
}  // namespace vw::packets
