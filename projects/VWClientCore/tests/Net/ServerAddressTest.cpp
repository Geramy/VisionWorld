#include <VWClientCore/Net/ServerAddress.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

void expect_parsed(std::string_view text, const std::string& host, std::uint16_t port) {
    const auto address = ServerAddress::parse(text);
    ASSERT_TRUE(address) << text;
    EXPECT_EQ(address->host, host);
    EXPECT_EQ(address->port, port);
}

TEST(ServerAddressTest, ReadsWhatPeopleType) {
    expect_parsed("192.168.1.20", "192.168.1.20", ServerAddress::kDefaultPort);
    expect_parsed("  world.example:9000 ", "world.example", 9000);
    expect_parsed("fe80::1", "fe80::1", ServerAddress::kDefaultPort);
    expect_parsed("[::1]:9000", "::1", 9000);
    expect_parsed("[::1]", "::1", ServerAddress::kDefaultPort);
}

TEST(ServerAddressTest, RefusesWhatIsNotAnAddress) {
    for (const auto* text : {"", "  ", ":7777", "host:", "host:0", "host:70000", "host:12a", "[::1",
                             "[::1]9000", "two words"}) {
        EXPECT_FALSE(ServerAddress::parse(text)) << text;
    }
}

}  // namespace
}  // namespace vw::client
