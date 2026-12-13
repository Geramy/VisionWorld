#include "StoryCity.hpp"

#include <VWBot/Chat/ChatStory.hpp>
#include <VWBot/Chat/MailStory.hpp>
#include <VWBot/Friends/FriendStory.hpp>
#include <VWBot/Friends/RemovalStory.hpp>
#include <VWBot/Inventory/GiftStory.hpp>
#include <VWBot/Ownership/LandStory.hpp>
#include <VWBot/Things/ModelStory.hpp>
#include <VWBot/Things/ThingStory.hpp>

#include <VWClientCore/Net/SocketVisitor.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

using Transport = vw::client::SocketVisitor;

struct Player {
    Player(const std::string& host, std::uint16_t port, const std::string& name)
        : transport(vw::net::SocketTransport::connect(host, port, std::chrono::seconds{30}),
                    name),
          client(transport, Transport::kServer) {
        client.join(name);
    }

    Transport transport;
    vw::client::WorldClient<Transport> client;
};

using Problems = std::vector<std::string>;

/// Throws std::invalid_argument for a part that no story has.
template <typename LetTimePass>
Problems play(const std::string& part, Player& ann, Player& bob, const vw::land::CityPlace& city,
              const LetTimePass& pass) {
    vw::bot::LandStory<Transport> land{ann.client, bob.client, {.city = city}, pass};
    vw::bot::ThingStory<Transport> things{ann.client, bob.client, city, pass};
    vw::bot::ModelStory<Transport> models{ann.client, bob.client, city, pass};
    vw::bot::FriendStory<Transport> friends{ann.client, bob.client, pass};
    vw::bot::ChatStory<Transport> chat{ann.client, bob.client, pass};
    vw::bot::MailStory<Transport> mail{ann.client, bob.client, pass};
    vw::bot::GiftStory<Transport> gifts{ann.client, bob.client, pass};
    vw::bot::RemovalStory<Transport> removal{ann.client, bob.client, pass};
    const std::map<std::string, std::function<Problems()>> parts{
        {"build", [&] { return land.build(); }},
        {"verify", [&] { return land.verify(); }},
        {"furnish", [&] { return things.build(); }},
        {"verify-things", [&] { return things.verify(); }},
        {"import", [&] { return models.import(); }},
        {"verify-models", [&] { return models.verify(); }},
        {"befriend", [&] { return friends.build(); }},
        {"verify-friends", [&] { return friends.verify(); }},
        {"give", [&] { return gifts.give(); }},
        {"verify-given", [&] { return gifts.verify_given(); }},
        {"take", [&] { return gifts.take(); }},
        {"part", [&] { return friends.part(); }},
        {"verify-parted", [&] { return friends.verify_parted(); }},
        {"talk", [&] { return chat.talk(); }},
        {"report", [&] { return chat.report(); }},
        {"talk-parted", [&] { return chat.talk_parted(); }},
        {"write", [&] { return mail.write(); }},
        {"read", [&] { return mail.read(); }},
        {"read-nothing", [&] { return mail.read_nothing(); }},
        {"write-parted", [&] { return mail.write_parted(); }},
        {"remove", [&] { return removal.remove(false); }},
        {"verify-removed", [&] { return removal.verify(); }},
    };
    const auto found = parts.find(part);
    if (found == parts.end()) {
        throw std::invalid_argument("--part must name a part of a story");
    }
    return found->second();
}

}  // namespace

/// Plays Ann and Bob against a TrustingServerMain: `--port N --part build`,
/// or another part of a story. In a world where others are, `--names Ida,Max` are the names
/// of both, and `--city-x 3 --city-z 4` a place that nobody has, so many cities to the east and to the
/// south of where they arrive.
/// Returns 0 when all is as it should be.
int main(int argc, char** argv) {
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const vw::CommandLine line{arguments, {"host", "port", "part", "names", "city-x", "city-z"}};
        const auto port = line.number<std::uint16_t>("port", 0);
        const auto host = line.text("host", "127.0.0.1");
        const auto names = line.text("names", "Ann,Bob");
        const auto comma = names.find(',');
        Player ann{host, port, names.substr(0, comma)};
        Player bob{host, port, names.substr(comma + 1)};
        const auto pass = [&] {
            constexpr std::chrono::milliseconds kStep{20};
            std::this_thread::sleep_for(kStep);
            ann.client.receive();
            bob.client.receive();
            ann.transport.flush();
            bob.transport.flush();
            return kStep;
        };
        // The rights at the start come after the land that Ann has, which says where her city is.
        const auto know_enough = [&] { return ann.client.known_land().rights() && bob.client.known_land().rights(); };
        for (int i = 0; i < 1'500 && !know_enough(); ++i) {
            pass();
        }
        const auto city = vw::bot::StoryCity::of(ann.client, static_cast<std::int32_t>(line.number("city-x", 0U)),
                                                 static_cast<std::int32_t>(line.number("city-z", 2U)));
        const auto problems = play(line.text("part", "build"), ann, bob, city, pass);
        for (const auto& problem : problems) {
            std::printf("%s\n", problem.c_str());
        }
        return problems.empty() ? 0 : 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
