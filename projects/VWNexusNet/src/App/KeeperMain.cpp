#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/KeeperOptions.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/GroupKeeper.hpp>
#include <VWNexusNet/Keeper/KeeperServer.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>
#include <thread>

namespace {

using namespace vw::nexus;

constexpr std::chrono::milliseconds kPause{50};

void put_out_the_banned(GroupKeeper& keeper) {
    try {
        for (const auto& banned : keeper.apply_bans()) {
            std::printf("Banned: %s\n", banned.fingerprint().c_str());
            std::fflush(stdout);
        }
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string{"Nobody new is banned: "} + error.what());
    }
}

void keep(const KeeperOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    std::printf("Public key: %s\n", PublicKey{identity.public_key()}.text().c_str());
    std::fflush(stdout);

    NexusSession session{options.network,
                         {identity, options.name, options.data / "network.json"}};
    const auto client = PatientJoin::run(session, vw::StopSignal::received, [](const auto& reason) {
        std::printf("Not in the network yet: %s\n", reason.c_str());
        std::fflush(stdout);
    });
    if (!client) {
        return;
    }
    std::printf("In the network with the key %s\n", session.network_key().c_str());
    GroupKeeper keeper{client, identity, {options.data / "bans.txt", options.worlds}};
    const KeeperServer server{options.socket, options.rights, [&keeper](const auto& request) {
        auto answer = keeper.answer(request);
        if (request.wish == KeeperRequest::Wish::WorldPlace) {
            std::printf("A world server asks for a place: %s\n", answer.empty() ? "no" : "yes");
            std::fflush(stdout);
        }
        return answer;
    }};
    const Housekeeping housekeeping{session, [&keeper] { put_out_the_banned(keeper); }};
    std::printf("Keeping the group\n");
    std::fflush(stdout);
    while (!vw::StopSignal::received()) {
        std::this_thread::sleep_for(kPause);
    }
    std::printf("Stopped\n");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        keep(KeeperOptions::from(
            {arguments,
             {"data", "socket", "desk-user", "world-user", "worlds", "name", "nexus-domain",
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
