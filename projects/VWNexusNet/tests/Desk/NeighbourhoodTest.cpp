#include <VWNexusNet/Desk/Neighbourhood.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

std::string of(const char* address) {
    return Neighbourhood::of(net::SocketAddress::resolve(address, 1).front());
}

TEST(NeighbourhoodTest, AnIpv4AddressStandsForItself) {
    EXPECT_EQ(of("192.0.2.1"), of("192.0.2.1"));
    EXPECT_NE(of("192.0.2.1"), of("192.0.2.2"));
    EXPECT_EQ(of("::ffff:192.0.2.1"), of("192.0.2.1"));
}

TEST(NeighbourhoodTest, AnIpv6NetworkCountsAsOne) {
    EXPECT_EQ(of("2001:db8:1:2::1"), of("2001:db8:1:2:ffff:ffff:ffff:ffff"));
    EXPECT_NE(of("2001:db8:1:2::1"), of("2001:db8:1:3::1"));
}

}  // namespace
}  // namespace vw::nexus
