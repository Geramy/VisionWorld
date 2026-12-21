#include <VWServer/App/ServerOptions.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::server {
namespace {

ServerOptions from(const std::vector<const char*>& arguments) {
    return ServerOptions::from(
        {arguments, {"listen", "port", "max-players", "unencrypted-test"}});
}

TEST(ServerOptionsTest, ListensWhereNobodyElseCanListenIn) {
    EXPECT_EQ(from({}).listen_address, "127.0.0.1");
    for (const auto* address : {"127.0.0.1", "::1", "localhost"}) {
        EXPECT_EQ(from({"--listen", address}).listen_address, address);
    }
}

TEST(ServerOptionsTest, RefusesEveryOtherAddress) {
    for (const auto* address :
         {"0.0.0.0", "::", "192.168.1.20", "10.64.0.2", "8.8.8.8"}) {
        EXPECT_THROW(from({"--listen", address}), std::invalid_argument) << address;
        EXPECT_THROW(from({"--listen", address, "--unencrypted-test", "no"}), std::invalid_argument);
    }
}

TEST(ServerOptionsTest, DefaultsToUnlimitedPlayers) {
    EXPECT_EQ(from({}).max_players, 0U);
    EXPECT_EQ(from({}).rules().max_connections(), 0U);
    EXPECT_EQ(from({"--max-players", "70000"}).max_players, 70'000U);
}

TEST(ServerOptionsTest, ListensAnywhereInATest) {
    EXPECT_EQ(from({"--listen", "0.0.0.0", "--unencrypted-test", "yes"}).listen_address, "0.0.0.0");
    EXPECT_THROW(from({"--unencrypted-test", "maybe"}), std::invalid_argument);
}

}  // namespace
}  // namespace vw::server
