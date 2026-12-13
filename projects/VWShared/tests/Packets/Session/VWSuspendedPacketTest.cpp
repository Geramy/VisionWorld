#include "../Core/RoundTrip.hpp"

#include <VWShared/Packets/Session/VWSuspendedPacket.hpp>

#include <chrono>

namespace vw::packets {
namespace {

TEST(VWSuspendedPacketTest, SaysUntilWhen) {
    const land::Term term{.until = land::Time{std::chrono::seconds{1'800'000'000}}};
    const auto arrived = round_trip(VWSuspendedPacket{term});
    ASSERT_TRUE(arrived);
    EXPECT_EQ(arrived->term(), term);
    const auto for_good = round_trip(VWSuspendedPacket{land::Term{}});
    ASSERT_TRUE(for_good);
    EXPECT_FALSE(for_good->term().until);
}

}  // namespace
}  // namespace vw::packets
