#include "TestHeadset.hpp"

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Net/WrappedTransport.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <optional>

namespace vw::server {
namespace {

struct TrustingLoopback : net::WrappedTransport<TrustingLoopback, net::LoopbackTransport> {
    explicit TrustingLoopback(net::LoopbackTransport inner) : WrappedTransport(std::move(inner)) {}
    [[nodiscard]] static bool do_vouches_for(PeerId, const PersonProof&) { return true; }
    [[nodiscard]] static std::optional<DeviceKey> do_device_of(PeerId peer) {
        return DeviceKey{{static_cast<std::uint8_t>(static_cast<std::uint64_t>(peer))}};
    }
};

TEST(ScriptIdeInAWorldTest, ScriptIdePacketsCompileSaveRunAndInspectOverWire) {
    net::LoopbackNetwork net;
    TrustingLoopback server_transport{net.attach(kServer)};
    WorldRules rules{};
    WorldServer<TrustingLoopback> world{server_transport, rules};
    TestHeadset ada{net, PeerId{1}};
    TestHeadset grace{net, PeerId{2}};
    TimePoint now{};
    const auto step = [&] {
        now += std::chrono::milliseconds{33};
        world.step(now);
        ada.receive();
        grace.receive();
    };

    ada.send(packets::VWPersonProofPacket{PersonProof{.person = PersonKey{{1}}}});
    grace.send(packets::VWPersonProofPacket{PersonProof{.person = PersonKey{{2}}}});
    ada.send(packets::VWHelloPacket{kProtocolVersion, "Ada"});
    grace.send(packets::VWHelloPacket{kProtocolVersion, "Grace"});
    for (int i = 0; i < 4; ++i) { step(); }
    world.land().maker().wait_for(rules.spawn);
    step();

    const auto city = land::CityGrid{}.at(3, -2);
    const auto spot = land::CityGrid{}.place(3, -2, {300, 0, 300});
    world.land().maker().wait_for(spot);
    ada.send(packets::VWTravelRequestPacket::to_place(1, 0, spot));
    for (int i = 0; i < 4; ++i) { step(); }
    ada.send(packets::VWLandRequestPacket{1, land::ClaimCity{.place = city, .name = "AdaTown"}});
    step();
    EXPECT_TRUE(world.finish(std::chrono::seconds{2}));
    step();
    auto local = things::CityFrame{city}.local(at_height(spot, world.land().height_at(spot)));
    local.y += 0.5F;
    ada.send(packets::VWThingRequestPacket{
        2, things::PlaceThing{.city = city,
                              .form = {.shape = things::Shape::Box},
                              .pose = {.place = things::ThingPlace::at(local)}}});
    step();
    EXPECT_TRUE(world.finish(std::chrono::seconds{2}));
    step();
    ASSERT_NE(ada.last_made, 0U) << "refusal="
                                 << (ada.last_refusal ? static_cast<int>(*ada.last_refusal) : -1);
    const ThingId placed_id{ada.last_made};

    ada.send(packets::VWScriptRequestPacket{
        9, {.thing = placed_id,
            .action = things::ScriptAction::SaveAndRun,
            .source = "print('ide live')\nfunction loop(dt) end\n"}});
    step();

    ASSERT_TRUE(ada.script_state.has_value());
    EXPECT_EQ(ada.script_state->request(), 9U);
    EXPECT_TRUE(ada.script_state->state().can_edit);
    EXPECT_TRUE(ada.script_state->state().is_running);
    ASSERT_FALSE(ada.script_state->state().console.empty());
    EXPECT_EQ(ada.script_state->state().console.front(), "ide live");

    grace.send(packets::VWScriptRequestPacket{
        10, {.thing = placed_id, .action = things::ScriptAction::Load}});
    step();

    ASSERT_TRUE(grace.script_state.has_value());
    EXPECT_FALSE(grace.script_state->state().can_edit);
    EXPECT_TRUE(grace.script_state->state().source.empty());

    // Save a helicopter door & stick script and click parts over the wire (`VWThingClickPacket`).
    ada.send(packets::VWScriptRequestPacket{
        11, {.thing = placed_id,
             .action = things::ScriptAction::SaveAndRun,
             .source = R"(
                 object:onPartClick("CabinDoor", function(_p, _name, id)
                     object:playAnimation("OpenDoor", false, 1.0)
                     object:setPartSolid(id, false)
                 end)
                 object:onPartClick(2, function(_p, _name, id)
                     object:playAnimation("SpinRotors", true, 3.0)
                     object:setPartTransform(id, 0, 0, 0, -12, 0, 0)
                 end)
             )"}});
    step();

    grace.send(packets::VWThingClickPacket{{placed_id, 1, "CabinDoor"}});
    step();
    ASSERT_TRUE(ada.thing_anim.has_value());
    ASSERT_TRUE(grace.thing_anim.has_value());
    EXPECT_EQ(ada.thing_anim->state().disabled_parts_mask, 1ULL << 1U);
    ASSERT_EQ(ada.thing_anim->state().animations.size(), 1U);
    EXPECT_EQ(ada.thing_anim->state().animations[0].name, "OpenDoor");

    ada.send(packets::VWThingClickPacket{{placed_id, 2, "CyclicStick"}});
    step();
    ASSERT_EQ(grace.thing_anim->state().animations.size(), 2U);
    EXPECT_EQ(grace.thing_anim->state().animations[1].name, "SpinRotors");
    ASSERT_EQ(grace.thing_anim->state().overrides.size(), 1U);
    EXPECT_EQ(grace.thing_anim->state().overrides[0].part_id, 2U);
    EXPECT_FLOAT_EQ(grace.thing_anim->state().overrides[0].rx, -12.0F);
}

}  // namespace
}  // namespace vw::server
