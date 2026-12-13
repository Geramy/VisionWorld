#include "RunningServer.hpp"
#include "TestWorld.hpp"

#include <VWNexusNet/Desk/CodeDesk.hpp>
#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Group/WorldGroup.hpp>
#include <VWNexusNet/Keeper/KeeperLicence.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <fstream>
#include <memory>
#include <optional>

namespace vw::nexus {
namespace {

using Wish = KeeperRequest::Wish;

/// The spare keeper, on a machine of its own that keeps nothing of the first one but the
/// certificate that it got in time.
class SpareKeeperTest : public test::TestWorld {
protected:
    SpareKeeperTest() {
        write("spares.txt", spare_.public_key());
        write("helpers.txt", {});
        static_cast<void>(session_.join());
        static_cast<void>(first_->put_machines_in_order());
        static_cast<void>(world_.client());
    }

    void write(const std::string& file, const std::optional<PublicKey::Bytes>& key) const {
        std::ofstream{directory_ / file} << (key ? PublicKey{*key}.text() : "# nobody") << '\n';
    }

    [[nodiscard]] GroupKeeper::Options first_options() const {
        auto options = options_with(1);
        options.machines = {directory_ / "helpers.txt", directory_ / "spares.txt"};
        return options;
    }

    void give_licence() {
        std::ofstream{directory_ / "licence", std::ios::binary}
            << first_->answer({Wish::SpareCertificate, spare_.public_key()});
    }

    /// Nothing is left of the first machine, and nobody stops the devices that it had.
    GroupKeeper take_over() {
        first_.reset();
        owner_.client().disable_mesh();
        world_.client().disable_mesh();
        for (const auto* const file : {"bans.txt", "worlds.txt", "group.txt", "spares.txt"}) {
            std::filesystem::remove(directory_ / file);
        }
        const auto own = directory_ / "own";
        std::filesystem::create_directories(own);
        write("own/helpers.txt", {});
        write("own/spares.txt", {});
        std::ofstream{own / "bans.txt"} << world_.key().fingerprint() << " is gone\n";
        return {session_.join(),
                spare_,
                {own / "bans.txt",
                 own / "worlds.txt",
                 own / "group.txt",
                 1,
                 {own / "helpers.txt", own / "spares.txt"},
                 owner_.key(),
                 directory_ / "licence"}};
    }

    const lnsdk::Identity spare_ = somebody();
    std::optional<GroupKeeper> first_{std::in_place, owner_.session.join(), owner_.identity,
                                      first_options()};
    NexusSession session_{
        network_.settings(),
        {spare_, "spare", directory_ / "spare.json", 0,
         [this] { return first_->answer({Wish::SparePlace, spare_.public_key()}); }}};
};

TEST_F(SpareKeeperTest, AKnownAndANewPlayerGetInWhenTheFirstMachineIsGone) {
    auto& known = join_as("known");
    ASSERT_TRUE(known.client().accept_invite(first_->answer({Wish::PlayerCode})).ok);
    give_licence();
    auto keeper = take_over();
    EXPECT_TRUE(keeper.put_out().banned.contains(world_.key()));
    static_cast<void>(keeper.put_machines_in_order());

    auto& next_world = join_as("next-world", [&] {
        return keeper.answer({Wish::WorldPlace, devices_.back().key().bytes()});
    });
    const auto client = next_world.session.join();
    const auto certificate = keeper.answer({Wish::WorldCertificate, next_world.key().bytes()});
    auto world =
        NexusTransport::listen(client, WorldDoor::kWorldPort, 4,
                               std::make_shared<WorldBadge>(next_world.identity, certificate));
    const test::RunningServer serving{world};
    CodeDesk desk{[&keeper] { return std::optional{keeper.answer({Wish::PlayerCode})}; }, {}};
    const auto key = somebody();
    const DeskServer door{
        desk, key, keeper.answer({Wish::DeskCertificate, key.public_key()}), {"127.0.0.1", 0}, {}};

    for (auto* const player : {&known, &join_as("new")}) {
        const auto servers = WorldGroup::enter(
            player->client(), {"127.0.0.1", door.port(), owner_.key()}, kTimeout);
        ASSERT_EQ(servers.size(), 1U);
        EXPECT_EQ(servers.front().key, next_world.key());
        const auto transport = NexusTransport::connect(
            player->session.join(), servers.front().address, WorldDoor::kWorldPort,
            {owner_.key(), player->session.device_key()}, kTimeout);
        EXPECT_EQ(transport.peer_count(), 1U);
    }
}

/// Nexus takes the rights of the key on a deleted group away from the group around it.
TEST_F(SpareKeeperTest, StaysAnAdminWhenAHelperDeletesTheGroupThatItMade) {
    auto keeper = take_over();
    const auto helper = somebody();
    write("own/helpers.txt", helper.public_key());
    NexusSession session{network_.settings(),
                         {helper, "helper", directory_ / "helper.json", 0,
                          [&] { return keeper.answer({Wish::HelperPlace, helper.public_key()}); },
                          true}};
    auto& client = *session.join();
    static_cast<void>(keeper.put_machines_in_order());
    ASSERT_TRUE(client.delete_node(client.get_tree_node(client.node_id()).value.parent_id).ok);
    EXPECT_NE(keeper.answer({Wish::PlayerCode}), "");
}

TEST_F(SpareKeeperTest, SignsNothingWithoutTheFirstOne) {
    const auto nobody = somebody().public_key();
    EXPECT_EQ(first_->answer({Wish::SpareCertificate, nobody}), "") << "not on the list";
    auto keeper = take_over();
    EXPECT_THROW(static_cast<void>(keeper.answer({Wish::DeskCertificate, nobody})),
                 std::runtime_error);
    EXPECT_EQ(keeper.answer({Wish::SpareCertificate, nobody}), "");
}

}  // namespace
}  // namespace vw::nexus
