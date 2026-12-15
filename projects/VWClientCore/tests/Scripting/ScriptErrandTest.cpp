#include <VWClientCore/Scripting/ScriptErrand.hpp>
#include <VWClientCore/Things/ThingOptions.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

TEST(ScriptErrandTest, ForwardsWishesAndPublishesServerStates) {
    constexpr PeerId kServer{1000};
    constexpr PeerId kPlayer{1};
    net::LoopbackNetwork net;
    auto server_side = net.attach(kServer);
    auto client_side = net.attach(kPlayer);
    std::uint32_t visits = 0;
    WorldVisit<net::LoopbackTransport> visit{client_side, kServer, visits, "Ada"};
    ScriptLink link;
    ScriptErrand errand{link};

    server_side.send(kPlayer, packets::VWWelcomePacket{
                                  PlayerId{1}, 30, land::CityGrid{}.place(0, 0, {512, 0, 512}), PersonId{1}});
    static_cast<void>(visit.receive());
    visit.run(errand);

    link.open(ThingId{77});
    visit.run(errand);
    std::optional<packets::VWScriptRequestPacket> seen;
    server_side.poll([&](PeerId, packets::Channel, ByteView frame) {
        if (!frame.empty() && frame[0] == static_cast<std::byte>(packets::PacketId::ScriptRequest)) {
            seen = packets::VWScriptRequestPacket::parse(frame.subspan(1));
        }
    });
    ASSERT_TRUE(seen.has_value());
    EXPECT_EQ(seen->body().thing, ThingId{77});
    EXPECT_EQ(seen->body().action, things::ScriptAction::Load);

    things::ScriptState reply{};
    reply.thing = ThingId{77};
    reply.can_edit = true;
    reply.is_running = true;
    reply.source = "print('ok')";
    server_side.send(kPlayer, packets::VWScriptStatePacket{seen->request(), reply});
    static_cast<void>(visit.receive());
    visit.run(errand);

    const auto view = link.view();
    ASSERT_TRUE(view->state.has_value());
    EXPECT_TRUE(view->state->can_edit);
    EXPECT_EQ(view->state->source, "print('ok')");
}

TEST(ScriptErrandTest, ThingOptionsOpensEditInspectorInsteadOfSeparateScriptRow) {
    ThingsLink things_link;
    ThingDesk desk{things_link, [](const std::string&) {}};
    OptionList options;
    ThingId opened{};
    ThingOptions::add(options, desk, {}, [&](ThingId id) { opened = id; });

    Target target{};
    target.abilities = {Ability::Thing};
    target.thing = ThingId{123};
    target.is_own_thing = true;
    target.land = LandNews{.facts = {.actions = land::ActionSet{land::Action::Build}}};

    const auto shown = options.for_target(target);
    EXPECT_EQ(std::ranges::find_if(shown, [](const Option& o) { return o.id == "thing-script"; }), shown.end());
    const auto it = std::ranges::find_if(shown, [](const Option& o) { return o.id == "thing-edit"; });
    ASSERT_NE(it, shown.end());
    EXPECT_EQ(it->name, "Edit");
    it->act(target);
    EXPECT_EQ(opened, ThingId{123});
}

}  // namespace
}  // namespace vw::client
