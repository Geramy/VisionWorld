#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

TEST(TunnelAddressTest, ReadsWhatNexusWrites) {
    EXPECT_EQ(TunnelAddress::parse("10.64.0.3/32"), TunnelAddress{0x0A40'0003});
    EXPECT_EQ(TunnelAddress::parse("10.64.0.3"), TunnelAddress{0x0A40'0003});
    EXPECT_EQ(TunnelAddress{0x0A40'0003}.text(), "10.64.0.3");
}

TEST(TunnelAddressTest, RefusesAnythingElse) {
    for (const auto* text : {"", "/32", "10.64.0", "10.64.0.0/10", "10.64.0.300", "fd00::1"}) {
        EXPECT_FALSE(TunnelAddress::parse(text)) << text;
    }
}

}  // namespace
}  // namespace vw::nexus
