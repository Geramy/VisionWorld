#include "../Group/TestWorld.hpp"

namespace vw::nexus {
namespace {

/// A device signs what any server of the network gives it at a login. The key of the
/// keeper also signs certificates, so a server must not get one of those signed.
class LoginChallengeTest : public test::TestWorld {
protected:
    /// How many signatures a server gets that wants this many bytes signed.
    int signatures_for(std::size_t bytes) {
        network_.challenge_with(bytes);
        const auto before = network_.count_signatures();
        auto& device = join_as("device" + std::to_string(bytes));
        try {
            static_cast<void>(device.client());
        } catch (const std::runtime_error&) {
            // It cannot log in. Here only counts what it signed.
        }
        lnsdk::ServerConfig config;
        config.servers = {{network_.settings().server, network_.settings().port, true}};
        lnsdk::LemonadeNexusClient client{config};
        client.set_identity(device.identity);
        static_cast<void>(client.set_genesis_key(network_.settings().genesis_key));
        static_cast<void>(client.join_network("again", ""));
        return network_.count_signatures() - before;
    }
};

TEST_F(LoginChallengeTest, ADeviceSignsNothingButThirtyTwoBytes) {
    EXPECT_GE(signatures_for(32), 3) << "the login, the join, and the join on its own";
    for (const std::size_t bytes : {0U, 1U, 31U, 33U, 64U, 250U}) {
        EXPECT_EQ(signatures_for(bytes), 0) << bytes;
    }
}

}  // namespace
}  // namespace vw::nexus
