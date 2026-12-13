#include "FileOfTest.hpp"
#include "StandInNetwork.hpp"

#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/GroupKeeper.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::nexus {
namespace {

using Wish = KeeperRequest::Wish;

/// The network takes what the keeper and the world server want, and writes it later.
class LateWritingTest : public ::testing::Test {
protected:
    /// Longer than the SDK waits, so it gives up at least twice.
    static constexpr std::chrono::seconds kPause{60};

    ~LateWritingTest() override { std::filesystem::remove_all(directory_); }

    /// A program that starts with what its last run left in its directory.
    struct Program {
        Program(const test::StandInNetwork& network, const std::filesystem::path& data,
                std::function<std::string()> invite = {})
            : identity(FileIdentity::load_or_create(data / "identity.json")),
              session(network.settings(),
                      {identity, data.filename(), data / "network.json", 0, std::move(invite)}) {}

        [[nodiscard]] NexusClient join() {
            return PatientJoin::run(
                session, [] { return false; },
                [this](const std::string& reason) { failures.push_back(reason); });
        }
        [[nodiscard]] PublicKey key() const { return PublicKey{identity.public_key()}; }

        lnsdk::Identity identity;
        NexusSession session;
        std::vector<std::string> failures;
    };

    static std::size_t count_groups(const NexusClient& client) {
        return client->list_memberships().value.at("memberships").size();
    }

    static std::filesystem::path empty_directory() {
        auto directory = test::FileOfTest::named("data");
        std::filesystem::remove_all(directory);
        std::filesystem::create_directories(directory);
        return directory;
    }

    std::filesystem::path directory_ = empty_directory();
    test::StandInNetwork network_{directory_};
};

TEST_F(LateWritingTest, TheKeeperMakesItsGroupOnlyOnce) {
    network_.late().hold_for(kPause);
    std::optional<std::string> group;
    {
        Program keeper{network_, directory_ / "keeper"};
        const auto client = keeper.join();
        EXPECT_GE(keeper.failures.size(), 2U);
        EXPECT_EQ(count_groups(client), 1U);
        group = GroupLookup::owned_by(*client, keeper.key());
        ASSERT_TRUE(group);
    }
    Program again{network_, directory_ / "keeper"};
    const auto client = again.join();
    EXPECT_TRUE(again.failures.empty());
    EXPECT_EQ(count_groups(client), 1U);
    EXPECT_EQ(GroupLookup::owned_by(*client, again.key()), group);
}

TEST_F(LateWritingTest, TheWorldServerComesIntoTheGroupOfTheKeeper) {
    Program owner{network_, directory_ / "keeper"};
    GroupKeeper keeper{owner.join(), owner.identity,
                       {directory_ / "bans.txt", directory_ / "worlds.txt",
                        directory_ / "group.txt", 1}};
    const auto key = PublicKey{
        FileIdentity::load_or_create(directory_ / "world" / "identity.json").public_key()};
    Program world{network_, directory_ / "world", [&] {
        return keeper.answer({Wish::WorldPlace, key.bytes()});
    }};
    network_.late().hold_for(kPause);
    static_cast<void>(world.join());
    EXPECT_GE(world.failures.size(), 2U);
    EXPECT_FALSE(keeper.answer({Wish::WorldCertificate, key.bytes()}).empty())
        << "it is not in the group";
}

}  // namespace
}  // namespace vw::nexus
