#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/WorldServerOptions.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/CertificateErrand.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>
#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/FreedMemory.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <utility>

namespace {

using namespace vw::nexus;
using Land = vw::server::OwnershipOptions;

/// The keeper asks the network for a place.
constexpr std::chrono::seconds kKeeperTimeout{20};

/// No app believes a server without one. Nothing when the program has to stop.
std::optional<std::string> first_certificate(CertificateErrand& errand) {
    std::optional<std::string> certificate;
    while (!certificate && !vw::StopSignal::received()) {
        certificate = errand.run(CertificateAge::Clock::now());
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    return certificate;
}

void serve(const WorldServerOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    std::printf("World server %s\n", PublicKey{identity.public_key()}.fingerprint().c_str());
    std::fflush(stdout);

    const PublicKey key{identity.public_key()};
    const KeeperClient keeper{options.keeper, kKeeperTimeout};
    NexusSession session{
        options.network,
        {.identity = identity,
         .name = options.name,
         .memory = options.data / "network.json",
         .udp_port = options.tunnel_port,
         .invite = [&] {
             return keeper.require({KeeperRequest::Wish::WorldPlace, key.bytes()},
                                   "place for a world server");
         },
         .is_for_members = true}};
    const auto client = PatientJoin::run(session, vw::StopSignal::received, [](const auto& reason) {
        std::printf("Not in the network yet: %s\n", reason.c_str());
        std::fflush(stdout);
    });
    if (!client) {
        return;
    }
    std::printf("In the network with the key %s\n", session.network_key().c_str());
    CertificateErrand errand{keeper, OwnerCertificate::Purpose::World, key};
    const auto certificate = first_certificate(errand);
    if (!certificate) {
        return;
    }
    const auto badge = std::make_shared<WorldBadge>(identity, *certificate);
    auto transport = NexusTransport::listen(client, WorldDoor::kWorldPort,
                                            options.rules.max_connections(), badge);
    const Housekeeping housekeeping{session, [&] {
        if (auto next = errand.run(CertificateAge::Clock::now())) {
            badge->renew(*std::move(next));
        }
    }};
    vw::server::LandKeeping::with_store([&](auto stores) {
        vw::server::ServeLoop::run(transport, options.rules, std::move(stores),
                                   "Listening in the tunnel");
    });
}

}  // namespace

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        vw::FreedMemory::goes_back();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        serve(WorldServerOptions::from(
            {arguments,
             {"data", "name", "max-players", "connections-per-device", "tunnel-port", "keeper",
              "nexus-domain", "nexus-region", "nexus-server", "nexus-port", "nexus-key",
              "nexus-ca", vw::server::PlanetOptions::kPlanet,
              vw::server::PlanetOptions::kArriveEast, Land::kPerPerson, Land::kPerDevice, Land::kPerHour, Land::kServer}}));
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n%s\n", error.what(), WorldServerOptions::kUsage,
                     Land::kUsage, NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
