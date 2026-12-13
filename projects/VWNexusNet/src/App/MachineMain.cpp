#include <VWNexusNet/App/CoreFile.hpp>
#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/MachineOptions.hpp>
#include <VWNexusNet/Group/MachineView.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Net/PatientJoin.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <fstream>
#include <map>
#include <span>
#include <string>
#include <thread>

namespace {

using namespace vw::nexus;

constexpr std::chrono::milliseconds kPause{250};

void say(const std::string& line) {
    std::printf("%s\n", line.c_str());
    std::fflush(stdout);
}

std::string invite_in(const std::filesystem::path& file) {
    std::string invite;
    if (!(std::ifstream{file} >> invite)) {
        throw std::runtime_error("waits for an invite in " + file.string());
    }
    return invite;
}

/// Says when there is a way to a device that had none, and how long one answer takes.
class Roads {
public:
    void look(const std::vector<lnsdk::MeshPeer>& devices) {
        for (const auto& device : devices) {
            auto& known = known_[device.node_id];
            const auto is_new = device.is_online && device.latency_ms >= 0 &&
                                known != device.path;
            if (is_new) {
                known = device.path;
                say("Reaches " + device.hostname + " (" + device.path + ") in " +
                    std::to_string(device.latency_ms) + " ms");
            }
        }
    }

private:
    std::map<std::string, std::string> known_;
};

/// Does once what only an admin may, and takes it back.
void try_rights(MachineView& view, bool is_spare) {
    for (const auto& group : view.administered()) {
        say(std::string{view.tries_right_in(group) ? "Used" : "WARNING: could not use"} +
            " its right in " + group);
    }
    if (is_spare) {
        say(std::string{view.tries_right_over_machines() ? "Used" : "WARNING: could not use"} +
            " its right over the world servers");
    }
}

void stand_by(const MachineOptions& options) {
    const auto identity = FileIdentity::load_or_create(options.data / "identity.json");
    const PublicKey own{identity.public_key()};
    say("Public key: " + own.text());

    NexusSession session{options.network,
                         {.identity = identity,
                          .name = options.name,
                          .memory = options.data / "network.json",
                          .invite = [&] { return invite_in(options.invite); },
                          .is_server = options.is_helper,
                          .hides_address = !options.shows_address}};
    std::string problem;
    const auto client = PatientJoin::run(session, vw::StopSignal::received, [&](const auto& why) {
        if (problem != why) {
            say("Not in the network yet: " + why);
            problem = why;
        }
    });
    if (!client) {
        return;
    }
    say("In the network with the key " + session.network_key());

    MachineView view{client, options.founder, options.data / "group.txt"};
    std::string known = "?";
    const Housekeeping housekeeping{session, [&] {
        const auto lacks = options.is_helper ? view.lacks_as_helper() : view.lacks_as_spare();
        if (lacks == known) {
            return;
        }
        if (lacks.empty()) {
            say(options.is_helper ? "May run a part of the world: Tier 3 and admin"
                                  : "Stands by for the keeper: admin of the players' group");
            if (options.tries_rights) {
                try_rights(view, !options.is_helper);
            }
        } else {
            say("Waits. " + lacks);
        }
        known = lacks;
    }};
    for (Roads roads; !vw::StopSignal::received(); std::this_thread::sleep_for(kPause)) {
        roads.look(client->get_mesh_peers());
    }
    say("Stopped");
}

}  // namespace

int main(int argc, char** argv) {
    try {
        CoreFile::forbid();
        vw::StopSignal::listen();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        stand_by(MachineOptions::from(
            {arguments,
             {"place", "founder", "data", "name", "invite", "show-address", "try-rights",
              "nexus-domain", "nexus-region", "nexus-server", "nexus-port", "nexus-key",
              "nexus-ca"}}));
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n%s\n", error.what(), MachineOptions::kUsage,
                     NetworkSettings::kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
