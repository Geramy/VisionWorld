#include <VWNexusNet/App/DeskOptions.hpp>
#include <VWNexusNet/Desk/CertificateAge.hpp>
#include <VWNexusNet/Desk/CodeDesk.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWNexusNet/Net/NexusLog.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <optional>
#include <span>
#include <string>
#include <thread>

namespace {

using namespace vw::nexus;

constexpr std::chrono::milliseconds kPause{50};
/// A visit of an app ends after 8 s.
constexpr std::chrono::seconds kKeeperTimeout{6};

void say(const std::string& text) {
    std::printf("%s\n", text.c_str());
    std::fflush(stdout);
}

/// Opens once the keeper has signed the key of the desk, and from then on asks for a
/// new certificate long before the old one ends.
void serve(const DeskOptions& options) {
    NexusLog::silence();
    const auto identity = FileIdentity::load_or_create(options.data / "desk.json");
    const KeeperClient keeper{options.keeper, kKeeperTimeout};
    const KeeperRequest signature{KeeperRequest::Wish::DeskCertificate, identity.public_key()};
    CodeDesk desk{[&keeper] { return keeper.ask({KeeperRequest::Wish::PlayerCode}); }, {}};
    std::optional<DeskServer> server;
    CertificateAge age;

    for (; !vw::StopSignal::received(); std::this_thread::sleep_for(kPause)) {
        const auto now = CertificateAge::Clock::now();
        if (!age.is_due(now)) {
            continue;
        }
        if (const auto certificate = keeper.ask(signature); !certificate) {
            age.failed(now);
            if (age.should_warn(now)) {
                say(server ? "WARNING: the keeper has signed no new certificate for a week. "
                             "New players are locked out when the old one ends."
                           : "Waiting for the keeper of the group");
            }
        } else {
            age.renewed(now);
            if (server) {
                server->show(*certificate);
            } else {
                server.emplace(desk, identity, *certificate, options.door, DeskServer::Limits{});
                say("Listening for new players on port " + std::to_string(server->port()));
            }
        }
    }
    say("Stopped");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        serve(DeskOptions::from({arguments, {"data", "keeper", "listen", "port"}}));
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), DeskOptions::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
