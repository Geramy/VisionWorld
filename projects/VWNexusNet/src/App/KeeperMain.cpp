#include <VWNexusNet/App/CoreFile.hpp>
#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/KeeperOptions.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/GroupKeeper.hpp>
#include <VWNexusNet/Keeper/KeeperLicence.hpp>
#include <VWNexusNet/Keeper/KeeperServer.hpp>
#include <VWNexusNet/Keeper/NewFaces.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <set>
#include <span>
#include <string>
#include <thread>

namespace {

using namespace vw::nexus;

constexpr std::chrono::milliseconds kPause{250};

void say(const char* what, const std::set<PublicKey>& devices) {
    for (const auto& device : devices) {
        std::printf("%s: %s\n", what, device.fingerprint().c_str());
    }
    std::fflush(stdout);
}

/// Those in `now` that were not in `known`, which is `now` afterwards.
std::set<PublicKey> newcomers(const std::set<PublicKey>& now, std::set<PublicKey>& known) {
    auto added = now;
    std::erase_if(added, [&](const auto& device) { return known.contains(device); });
    known = now;
    return added;
}

/// Says of each device only once that it is in a place that nobody gave it, or that the
/// network does not let it go.
void put_out(GroupKeeper& keeper, std::size_t& players, std::set<PublicKey>& unknown,
             std::set<PublicKey>& failed) {
    try {
        auto round = keeper.put_out();
        if (round.players != players) {
            players = round.players;
            std::printf("Players in the group: %zu\n", players);
        }
        say("Banned", round.banned);
        say("Took the place of a world server, removed", round.strangers);
        say("In the place of a world server, but not known", newcomers(round.unknown, unknown));
        say("WARNING: cannot be removed", newcomers(round.failed, failed));
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string{"Nobody new is put out: "} + error.what());
    }
}

/// For the owner to look into. It stops nothing.
void count_others(lnsdk::LemonadeNexusClient& client, const PublicKey& owner) {
    try {
        std::printf("Other groups with the key of the keeper: %zu\n",
                    GroupLookup::others(client, owner));
    } catch (const std::exception& error) {
        std::printf("Other groups with the key of the keeper are not known: %s\n", error.what());
    }
}

/// Says what changed since `known`, which is `now` afterwards.
void look_after_machines(GroupKeeper& keeper, std::set<std::string>& known) {
    try {
        const auto now = keeper.put_machines_in_order();
        for (const auto& line : now) {
            if (!known.contains(line)) {
                std::printf("Machine %s\n", line.c_str());
            }
        }
        known = now;
        std::fflush(stdout);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string{"The machines keep their rights: "} + error.what());
    }
}

/// A program that asks must not be able to stop this one.
std::string answer(GroupKeeper& keeper, const KeeperRequest& request) {
    std::string answer;
    try {
        answer = keeper.answer(request);
    } catch (const std::exception& error) {
        std::printf("No answer: %s\n", error.what());
    }
    if (request.wish == KeeperRequest::Wish::WorldPlace) {
        std::printf("World server %s asks for a place: %s\n",
                    PublicKey{request.key}.fingerprint().c_str(), answer.empty() ? "no" : "yes");
    }
    std::fflush(stdout);
    return answer;
}

void keep(const KeeperOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    std::printf("Public key: %s\n", PublicKey{identity.public_key()}.text().c_str());
    std::fflush(stdout);

    NexusSession session{options.network,
                         {.identity = identity,
                          .name = options.name,
                          .memory = options.data / "network.json",
                          .is_for_members = true}};
    const auto client = PatientJoin::run(session, vw::StopSignal::received, [](const auto& reason) {
        std::printf("Not in the network yet: %s\n", reason.c_str());
        std::fflush(stdout);
    });
    if (!client) {
        return;
    }
    std::printf("In the network with the key %s\n", session.network_key().c_str());
    GroupKeeper keeper{
        client,
        identity,
        {options.data / "bans.txt",
         options.data / "worlds.txt",
         options.data / "group.txt",
         options.worlds,
         {options.data / "helpers.txt", options.data / "spares.txt"},
         options.founder,
         options.data / KeeperLicence::kFileName}};
    count_others(*client, options.founder.value_or(PublicKey{identity.public_key()}));
    const KeeperServer server{options.socket, options.rights, [&keeper](const auto& request) {
        return answer(keeper, request);
    }};
    std::size_t players = 0;
    std::set<PublicKey> unknown;
    std::set<PublicKey> failed;
    std::set<std::string> machines;
    Housekeeping housekeeping{session, [&] {
        put_out(keeper, players, unknown, failed);
        look_after_machines(keeper, machines);
    }};
    std::printf("Keeping the group\n");
    std::fflush(stdout);

    for (NewFaces faces; !vw::StopSignal::received(); std::this_thread::sleep_for(kPause)) {
        if (faces.in(client->get_mesh_peers())) {
            housekeeping.hurry();
        }
    }
    std::printf("Stopped\n");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        CoreFile::forbid();
        vw::StopSignal::listen();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        keep(KeeperOptions::from(
            {arguments,
             {"data", "socket", "desk-user", "world-user", "worlds", "name", "founder", "nexus-domain",
              "nexus-region", "nexus-server", "nexus-port", "nexus-key", "nexus-ca"}}));
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n", error.what(), KeeperOptions::kUsage,
                     NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
