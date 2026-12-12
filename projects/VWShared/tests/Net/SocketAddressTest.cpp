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

TEST(SocketAddressTest, NamesTheMachine) {
    EXPECT_EQ(SocketAddress::from_ipv4(0x0A400009, 7777).host(), "10.64.0.9");
    EXPECT_FALSE(SocketAddress::from_ipv4(0x0A400009, 7777).is_loopback());
    EXPECT_TRUE(SocketAddress::from_ipv4(0x7F000001, 7777).is_loopback());
    EXPECT_TRUE(SocketAddress::from_ipv4(5, 1).is_same_host(SocketAddress::from_ipv4(5, 2)));
    EXPECT_FALSE(SocketAddress::from_ipv4(5, 1).is_same_host(SocketAddress::from_ipv4(6, 1)));
    const auto v6 = SocketAddress::resolve("::1", 7777).front();
    EXPECT_EQ(v6.host(), "::1");
    EXPECT_TRUE(v6.is_loopback());
    EXPECT_TRUE(v6.is_same_host(v6.with_port(1)));
    EXPECT_FALSE(v6.is_same_host(SocketAddress::from_ipv4(0x7F000001, 7777)));
    EXPECT_FALSE(SocketAddress::resolve("fd00::9", 7777).front().is_loopback());
}

TEST(SocketAddressTest, KnowsWhatTheInternetCannotReach) {
    const auto is_private = [](const char* address) {
        return SocketAddress::resolve(address, 7777).front().is_private();
    };
    for (const auto* address : {"127.0.0.1", "10.0.0.1", "172.16.0.1", "172.31.255.254",
                                "192.168.1.20", "169.254.1.1", "::1", "fd00::9", "fc00::9",
                                "fe80::1"}) {
        EXPECT_TRUE(is_private(address)) << address;
    }
    for (const auto* address : {"0.0.0.0", "::", "8.8.8.8", "11.0.0.1", "172.15.0.1", "172.32.0.1",
                                "192.169.0.1", "2001:db8::1", "ff02::1"}) {
        EXPECT_FALSE(is_private(address)) << address;
    }
}

}  // namespace
}  // namespace vw::net
