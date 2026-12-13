#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWClientCore/World/WorldClient.hpp>
#include <VWNexusNet/App/NexusBotOptions.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Identity/FileIdentity.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Friends/FriendRequest.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <span>
#include <thread>
#include <vector>

namespace {

using namespace vw;
using Clock = std::chrono::steady_clock;

/// As the app does, see WorldConnection.
constexpr std::uint16_t kPollsPerSecond = 60;
constexpr std::chrono::milliseconds kBetweenVoices{20};
/// What speech needs at the rate we send it.
constexpr std::size_t kSoundBytes = 60;

enum class Way : std::uint8_t { Server, Straight };

/// How long voices were under way. Every program on a machine has the same steady clock.
class Delays {
public:
    static ByteBuffer voice(Way way, std::uint16_t step) {
        ByteBuffer sound(kSoundBytes);
        const auto now = Clock::now().time_since_epoch().count();
        std::memcpy(sound.data(), &now, sizeof now);
        sound.back() = static_cast<std::byte>(way);
        return packets::VWVoicePacket{wire::VoiceFrame{step, 1, 0}, std::move(sound)}.to_frame();
    }

    void hear(ByteView frame) {
        packets::PacketDispatcher<packets::VWVoicePacket>::dispatch(
            packets::Channel::Unreliable, frame, [this](const packets::VWVoicePacket& voice) {
                Clock::rep sent_at = 0;
                std::memcpy(&sent_at, voice.sound().data(), sizeof sent_at);
                const auto way = static_cast<std::size_t>(voice.sound().back()) % heard_.size();
                heard_[way].push_back(Clock::now() - Clock::time_point{Clock::duration{sent_at}});
            });
    }

    void print(Way way, const char* name) {
        auto& all = heard_[static_cast<std::size_t>(way)];
        std::ranges::sort(all);
        const auto at = [&](double share) {
            const auto number = static_cast<std::size_t>(share * static_cast<double>(all.size()));
            return all.empty() ? 0.0 : Milliseconds{all[std::min(number, all.size() - 1)]}.count();
        };
        std::printf("%s: %zu voices, half within %.1f ms, 95%% within %.1f ms, all within %.1f ms\n",
                    name, all.size(), at(0.5), at(0.95), at(1.0));
    }

private:
    using Milliseconds = std::chrono::duration<double, std::milli>;
    std::array<std::vector<Clock::duration>, 2> heard_;
};

void talk(nexus::NexusTransport& transport, bool is_friendly, std::chrono::seconds time) {
    client::WorldClient client{transport, nexus::NexusTransport::kServer};
    client::NeighbourLink link;
    client::ChatLink chat;
    client::NeighbourErrand errand{link, chat};
    link.is_microphone_on = true;
    client.join("talker");
    Delays delays;
    std::vector<PlayerId> neighbours;
    std::optional<Clock::time_point> ends_at;
    auto next_voice = Clock::now();
    auto has_asked = false;
    std::uint16_t step = 0;
    for (TickClock clock{kPollsPerSecond, Clock::now()};
         !StopSignal::received() && (!ends_at || Clock::now() < *ends_at);) {
        std::this_thread::sleep_until(clock.next_step_at());
        static_cast<void>(clock.take_due_steps(Clock::now()));
        client.receive();
        errand.run(client);
        while (const auto frame = link.from_neighbours.take()) {
            delays.hear(frame->second);
        }
        if (const auto* news = link.neighbours.take()) {
            neighbours = *news;
        }
        if (!neighbours.empty()) {
            const auto other = neighbours.front();
            ends_at = ends_at.value_or(Clock::now() + time);
            const auto person = client.known_land().person_of(other);
            if (is_friendly && person && !std::exchange(has_asked, true)) {
                client.ask(land::AskFriend{*person});
            }
            for (; next_voice < Clock::now(); next_voice += kBetweenVoices) {
                // Both ways at the same time, so that they compare.
                client.tell(packets::VWPassOnPacket{other, Delays::voice(Way::Server, ++step)});
                static_cast<void>(
                    transport.send_straight(other, Delays::voice(Way::Straight, step)));
            }
        }
        transport.flush();
    }
    delays.print(Way::Server, "Through the server");
    delays.print(Way::Straight, "Straight");
}

}  // namespace

/// Says something to whoever stands beside it, by way of the server and straight, and how long
/// the voices of the other one took. With --friendly yes it asks the other one to be friends.
int main(int argc, char** argv) {
    try {
        StopSignal::listen();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const CommandLine line{arguments,
                               {"desk", "desk-key", "data", "seconds", "friendly", "nexus-domain",
                                "nexus-region", "nexus-server", "nexus-port", "nexus-key",
                                "nexus-ca"}};
        const auto options = nexus::NexusBotOptions::from(line);
        const auto device = nexus::FileIdentity::load_or_create(options.data / "identity.json");
        const auto person = nexus::FileIdentity::load_or_create(options.data / "person.json");
        nexus::WorldDoor door{options.network, options.desk,
                              {device, "talker", options.data / "network.json"}};
        auto transport = door.open(person);
        talk(transport, line.text("friendly", "no") == "yes",
             std::chrono::seconds{options.crowd.seconds});
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
