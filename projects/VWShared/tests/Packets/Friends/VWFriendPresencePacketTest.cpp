#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>

#include <vector>

namespace vw::packets {
namespace {

TEST(VWFriendPresencePacketTest, ArrivesAsItWas) {
    const std::vector<land::FriendPresence> all{
        {},
        {.is_online = true, .city = {}, .city_name = {}, .player = {}},
        {.is_online = true, .city = land::CityPlace{-3, 9}, .city_name = "Ulm", .player = {}},
        {.is_online = true,
         .city = land::CityPlace{0, 0},
         .city_name = {},
         .player = PlayerId{12}},
    };
    for (const auto& presence : all) {
        const VWFriendPresencePacket packet{PersonId{8}, presence};
        const auto arrived = round_trip(packet);
        ASSERT_TRUE(arrived);
        EXPECT_EQ(arrived->person(), PersonId{8});
        EXPECT_EQ(arrived->presence(), presence);
        expect_harmless(packet);
    }
}

}  // namespace
}  // namespace vw::packets
