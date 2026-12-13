#include <VWClientCore/Net/AwayLink.hpp>
#include <VWClientCore/Net/DoorGuard.hpp>
#include <VWClientCore/Net/NetworkAway.hpp>
#include <VWClientCore/Net/ReturnPause.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWNexusNet/App/NexusBotOptions.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <iostream>
#include <memory>
#include <span>
#include <string>
#include <thread>

namespace {

using namespace vw;
using Clock = std::chrono::steady_clock;

using Door = client::DoorGuard<nexus::WorldDoor>;

volatile std::sig_atomic_t sockets_are_taken = 0;
/// What is asked of the player on its input, see read_wishes().
std::atomic<bool> is_wanted_inside = true;
std::atomic<bool> has_to_hang = false;

void say(const char* what) {
    const auto now = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch());
    std::printf("%.3f %s\n", now.count(), what);
    std::fflush(stdout);
}

constexpr std::chrono::milliseconds kLongestToSleep{500};

/// "leave" goes out of the world, "sleep" closes the sockets as before the system stops the
/// app, "enter" goes in again, and with "hang" before it the next call of Nexus never returns.
void read_wishes(Door& door) {
    for (std::string wish; std::getline(std::cin, wish);) {
        if (wish == "leave" || wish == "enter") {
            is_wanted_inside = wish == "enter";
        } else if (wish == "sleep") {
            door.sleep(kLongestToSleep);
            say("Asleep");
        } else if (wish == "hang") {
            has_to_hang = true;
        }
    }
}

/// Returns when the player has to go in again.
void play(Door& door, client::AwayLink::Stay& stay, nexus::NexusTransport& transport) {
    std::uint32_t visits = 0;
    client::WorldVisit visit{transport, nexus::NexusTransport::kServer, visits, "returning"};
    auto is_in = false;
    for (stay.begin(); !StopSignal::received() && is_wanted_inside;) {
        std::this_thread::sleep_for(std::chrono::milliseconds{16});
        if (std::exchange(sockets_are_taken, 0) != 0) {
            door.sleep(kLongestToSleep);
        }
        static_cast<void>(visit.receive());
        if (!std::exchange(is_in, visit.is_joined()) && is_in) {
            say("In the world");
        }
        if (!stay.may_go_on(Clock::now())) {
            return say("Stood still");
        }
        if (!transport.take_departed().empty()) {
            return say("Lost");
        }
        transport.flush();
    }
}

}  // namespace

/// Plays as the app does, see WorldConnection, and says when it is in the world. SIGUSR1 takes
/// the sockets of its tunnel away without an error, as the system does with a stopped app.
int main(int argc, char** argv) {
    StopSignal::listen();
    std::signal(SIGUSR1, [](int) { sockets_are_taken = 1; });
    const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
    const auto options = nexus::NexusBotOptions::from(
        {arguments, {"desk", "desk-key", "data", "nexus-domain", "nexus-region", "nexus-server",
                     "nexus-port", "nexus-key", "nexus-ca"}});
    const auto device = nexus::FileIdentity::load_or_create(options.data / "identity.json");
    const auto person = nexus::FileIdentity::load_or_create(options.data / "person.json");
    nexus::NexusSession::Device settings{device, "returning", options.data / "network.json"};
    Door door{[&](const std::shared_ptr<client::DoorSteps>& steps) {
                  auto own = settings;
                  own.on_step = [steps](std::string_view step) { steps->tell(step); };
                  return std::make_shared<nexus::WorldDoor>(options.network, options.desk, own);
              },
              [](std::string_view line) { say(std::string{line}.c_str()); }};
    std::thread{[&] { read_wishes(door); }}.detach();
    client::AwayLink away;
    const std::stop_source never;
    for (client::ReturnPause pause; !StopSignal::received();) {
        std::chrono::milliseconds before_next{};
        if (!is_wanted_inside) {
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
            continue;
        }
        try {
            client::AwayLink::Stay stay{away};
            auto transport = door.open(never.get_token(), [&](nexus::WorldDoor& way_in) {
                if (has_to_hang.exchange(false)) {
                    say("Hangs");
                    std::this_thread::sleep_for(std::chrono::hours{1});
                }
                return way_in.open(person);
            });
            const auto entered_at = Clock::now();
            play(door, stay, transport);
            if (!is_wanted_inside) {
                say("Left");
            }
            before_next = stay.was_called_off() ? pause.after_break()
                                                : pause.after_visit(Clock::now() - entered_at);
        } catch (const client::NetworkAway& error) {
            say(error.what());
            before_next = client::ReturnPause::after_no_network();
        } catch (const client::StillClosed& error) {
            say(error.what());
            before_next = pause.after_stuck();
        } catch (const std::runtime_error& error) {
            say(error.what());
            before_next = pause.after_failure();
        }
        away.pause(never.get_token(), before_next);
    }
    say("Stopped");
    // Some calls may still hang, and nobody waits for them.
    std::_Exit(0);
}
