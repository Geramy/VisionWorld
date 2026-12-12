#include <VWBot/Ownership/LandStory.hpp>

#include <VWClientCore/Net/SocketVisitor.hpp>
#include <VWShared/Core/CommandLine.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>
#include <thread>

namespace {

using Transport = vw::client::SocketVisitor;

struct Player {
    Player(std::uint16_t port, const char* name)
        : transport(vw::net::SocketTransport::connect("127.0.0.1", port, std::chrono::seconds{5}),
                    name),
          client(transport, Transport::kServer) {
        client.join(name);
    }

    Transport transport;
    vw::client::WorldClient<Transport> client;
};

}  // namespace

/// Plays Ann and Bob against a TrustingServerMain: `--port N --part build` or `verify`.
/// Returns 0 when all is as it should be.
int main(int argc, char** argv) {
    try {
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        const vw::CommandLine line{arguments, {"port", "part"}};
        const auto port = line.number<std::uint16_t>("port", 0);
        Player ann{port, "Ann"};
        Player bob{port, "Bob"};
        const auto pass = [&] {
            constexpr std::chrono::milliseconds kStep{20};
            std::this_thread::sleep_for(kStep);
            ann.client.receive();
            bob.client.receive();
            ann.transport.flush();
            bob.transport.flush();
            return kStep;
        };
        for (int i = 0; i < 250 && !(ann.client.is_joined() && bob.client.is_joined()); ++i) {
            pass();
        }
        vw::bot::LandStory<Transport> story{ann.client, bob.client, {.city = {0, 1}}, pass};
        const auto problems =
            line.text("part", "build") == "build" ? story.build() : story.verify();
        for (const auto& problem : problems) {
            std::printf("%s\n", problem.c_str());
        }
        return problems.empty() ? 0 : 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
