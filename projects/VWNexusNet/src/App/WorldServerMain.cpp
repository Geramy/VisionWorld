#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/WorldServerOptions.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>
#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>
#include <utility>

namespace {

using namespace vw::nexus;
using Land = vw::server::OwnershipOptions;

/// The keeper asks the network for a place.
constexpr std::chrono::seconds kKeeperTimeout{20};

void serve(const WorldServerOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    std::printf("World server %s\n", PublicKey{identity.public_key()}.fingerprint().c_str());
    std::fflush(stdout);

    const KeeperClient keeper{options.keeper, kKeeperTimeout};
    NexusSession session{
        options.network,
        {identity, options.name, options.data / "network.json", options.tunnel_port, [&] {
             return keeper.require({KeeperRequest::Wish::WorldPlace}, "place for a world server");
         }}};
    const auto client = PatientJoin::run(session, vw::StopSignal::received, [](const auto& reason) {
        std::printf("Not in the network yet: %s\n", reason.c_str());
        std::fflush(stdout);
    });
    if (!client) {
        return;
    }
    std::printf("In the network with the key %s\n", session.network_key().c_str());
    auto transport = NexusTransport::listen(client, WorldDoor::kWorldPort,
                                            options.rules.max_connections());
    const Housekeeping housekeeping{session};
    std::printf("Listening in the tunnel\n");
    std::fflush(stdout);
    vw::server::LandKeeping::with_store([&](auto store) {
        vw::server::ServeLoop::run(transport, options.rules, std::move(store));
    });
}

}  // namespace

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        serve(WorldServerOptions::from(
            {arguments,
             {"data", "name", "max-players", "connections-per-device", "tunnel-port", "keeper",
              "nexus-domain", "nexus-region", "nexus-server", "nexus-port", "nexus-key",
              "nexus-ca", Land::kPerPerson, Land::kPerDevice, Land::kPerHour, Land::kServer}}));
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n%s\n", error.what(), WorldServerOptions::kUsage,
                     Land::kUsage, NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
