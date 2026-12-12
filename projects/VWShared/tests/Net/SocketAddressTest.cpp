#include <VWShared/Net/SocketAddress.hpp>

#include <gtest/gtest.h>

namespace vw::net {
namespace {

TEST(SocketAddressTest, TellsIpv4AddressesApart) {
    const auto made = SocketAddress::from_ipv4(0x7F000001, 7777);
    const auto resolved = SocketAddress::resolve("127.0.0.1", 7777).front();

    EXPECT_EQ(made.ipv4(), 0x7F000001U);
    EXPECT_EQ(made.port(), 7777);
    EXPECT_EQ(made.ipv4(), resolved.ipv4());
    EXPECT_EQ(made.size(), resolved.size());
    EXPECT_EQ(SocketAddress::resolve("::1", 7777).front().ipv4(), std::nullopt);
}

}  // namespace
}  // namespace vw::net
