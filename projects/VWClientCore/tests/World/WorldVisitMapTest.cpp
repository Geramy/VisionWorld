#include <VWClientCore/World/WorldVisit.hpp>

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
const wire::WorldPosition kSpawn{0, 0, wire::Vec3{512, 0, 512}};

class WorldVisitMapTest : public testing::Test {
protected:
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kVisitor);
    std::uint32_t visits_ = 6;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ada"};
};

TEST_F(WorldVisitMapTest, AsksWhichCitiesAreFreeOnceTheMapIsOpen) {
    std::vector<packets::VWCityUsesQuestionPacket> asked;
    const auto listen = [&] {
        static_cast<void>(visit_.receive());
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.square(); }) {
                    asked.push_back(packet);
                }
            });
        });
    };
    visit_.show_map(MapView{kSpawn});
    listen();
    EXPECT_TRUE(asked.empty()) << "not let in yet";
    server_.send(kVisitor, packets::VWWelcomePacket{PlayerId{1}, 30, kSpawn});
    listen();
    ASSERT_EQ(asked.size(), 1U);
    EXPECT_FALSE(visit_.take_city_map());

    auto uses = std::make_shared<land::CityUses>();
    uses->square = asked.front().square();
    server_.send(kVisitor, packets::VWCityUsesPacket{asked.front().request(), uses});
    listen();
    const auto map = visit_.take_city_map();
    ASSERT_TRUE(map);
    EXPECT_EQ(map->look_of({3, -3}), CityLook::Free);
    EXPECT_FALSE(visit_.take_city_map()) << "nothing new";

    land::OwnArea own;
    own.place = {3, -3};
    own.tiles = land::TileSet::whole_city();
    server_.send(kVisitor, packets::VWOwnLandPacket::parts_of({own}).front());
    listen();
    const auto with_own = visit_.take_city_map();
    ASSERT_TRUE(with_own);
    EXPECT_EQ(with_own->look_of({3, -3}), CityLook::Own);
}

}  // namespace
}  // namespace vw::client
