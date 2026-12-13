#include <VWNexusNet/Net/DeviceDirectory.hpp>

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <gtest/gtest.h>

namespace vw::nexus {
namespace {

lnsdk::MeshPeer member(const std::string& address, std::uint8_t key) {
    lnsdk::MeshPeer peer;
    peer.tunnel_ip = address;
    DeviceKey bytes{};
    bytes.front() = key;
    peer.mgmt_pubkey = "ed25519:" + PublicKey{bytes}.text();
    peer.permissions = {"connect_private"};
    return peer;
}

TEST(DeviceDirectoryTest, NamesNobodyWhenTwoClaimTheSameAddress) {
    const auto devices = DeviceDirectory::list(
        {member("10.65.0.1/32", 1), member("10.65.0.2/32", 2), member("10.65.0.1/32", 3),
         member("10.65.0.1/32", 4), member("", 5), {}});
    ASSERT_EQ(devices.size(), 1U);
    EXPECT_EQ(devices.begin()->first, TunnelAddress::parse("10.65.0.2"));
    EXPECT_EQ(devices.begin()->second.front(), 2);
}

TEST(DeviceDirectoryTest, NamesNobodyWithoutARightInTheGroup) {
    auto other = member("10.65.0.3/32", 6);
    other.permissions.clear();
    EXPECT_TRUE(DeviceDirectory::list({other}).empty());
}

}  // namespace
}  // namespace vw::nexus
