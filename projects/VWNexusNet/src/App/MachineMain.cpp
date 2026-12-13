#include <VWNexusNet/App/CoreFile.hpp>
#include <VWNexusNet/App/Housekeeping.hpp>
#include <VWNexusNet/App/MachineOptions.hpp>
#include <VWNexusNet/Group/MachineView.hpp>
#include <VWNexusNet/Group/WorldRoad.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWNexusNet/Keeper/KeeperLicence.hpp>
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
#include <utility>

namespace {

using namespace vw::nexus;

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds kPause{250};
constexpr std::chrono::minutes kBetweenLooks{1};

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

/// Says when the way to a world server is another one than before.
class Roads {
public:
    explicit Roads(WorldRoad road) : road_(std::move(road)) {}

    void look() {
        try {
            for (const auto& trip : road_.go(kTries)) {
                tell(trip);
            }
        } catch (const std::exception& error) {
            say(error.what());
        }
    }

private:
    static constexpr std::size_t kTries = 10;

    void tell(const WorldRoad::Trip& trip) {
        const auto way = trip.answers.empty() ? "nothing" : trip.path;
        if (std::exchange(known_[trip.server], way) == way) {
            return;
        }
        const auto name = "World server " + trip.server.fingerprint();
        if (trip.answers.empty()) {
            say(name + " does not answer");
            return;
        }
        const auto text = [](std::chrono::microseconds time) {
            return std::to_string(static_cast<double>(time.count()) / 1000.0) + " ms";
        };
        say(name + " answers through the tunnel (" + trip.path + "): " +
            std::to_string(kTries) + " times, " + text(trip.answers.front()) + " at best, " +
            text(trip.answers[kTries / 2]) + " median, " + text(trip.answers.back()) +
            " at worst");
    }

    WorldRoad road_;
    std::map<PublicKey, std::string> known_;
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

/// Empty when this machine may sign for others in the place of the first keeper.
std::string problem_with(const KeeperLicence& licence) {
    try {
        static_cast<void>(licence.read(std::chrono::system_clock::now() + KeeperLicence::kSoon));
        return {};
    } catch (const std::runtime_error& error) {
        return error.what();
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
    const KeeperLicence licence{options.data / KeeperLicence::kFileName, options.founder, own};
    std::string known = "?";
    std::string unsigned_for = "?";
    const Housekeeping housekeeping{session, [&] {
        if (const auto now_unsigned_for = options.is_helper ? unsigned_for : problem_with(licence);
            std::exchange(unsigned_for, now_unsigned_for) != now_unsigned_for) {
            say(unsigned_for.empty() ? "May sign for others" : "WARNING: " + unsigned_for);
        }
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
    Roads roads{WorldRoad{client, options.founder, session.device_key()}};
    for (auto next = Clock::now(); !vw::StopSignal::received();
         std::this_thread::sleep_for(kPause)) {
        if (options.is_helper && Clock::now() >= next) {
            roads.look();
            next = Clock::now() + kBetweenLooks;
        }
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
