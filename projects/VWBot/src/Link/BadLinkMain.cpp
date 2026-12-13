#include <VWBot/Link/LinkRelay.hpp>
#include <VWShared/Core/CommandLine.hpp>
#include <VWShared/Core/StopSignal.hpp>

#include <chrono>
#include <cstdio>
#include <exception>
#include <span>
#include <stdexcept>
#include <thread>

namespace {

constexpr const char* kUsage =
    "vw_bad_link [--port 7778, or 0 for any] [--host 127.0.0.1] [--server 127.0.0.1]\n"
    "            [--server-port 7777] [--link good|fair|far|lossy|bursty|breaking] [--seed 1]\n"
    "Players connect to this port instead of the server's.";

}  // namespace

int main(int argc, char** argv) {
    using vw::net::SocketAddress;
    try {
        vw::StopSignal::listen();
        const vw::CommandLine line{
            std::span<const char* const>{argv + 1, static_cast<std::size_t>(argc - 1)},
            {"port", "host", "server", "server-port", "link", "seed"}};
        const auto door = SocketAddress::resolve(line.text("host", "127.0.0.1"),
                                                 line.number<std::uint16_t>("port", 7778));
        const auto server = SocketAddress::resolve(line.text("server", "127.0.0.1"),
                                                   line.number<std::uint16_t>("server-port", 7777));
        const auto link = line.text("link", "fair");
        auto relay = vw::bot::LinkRelay::open(door.front(), server.front(),
                                              vw::bot::LinkQuality::named(link),
                                              line.number<std::uint32_t>("seed", 1));
        std::printf("Listening on a %s link, port :%d\n", link.c_str(), relay.port());
        std::fflush(stdout);
        while (!vw::StopSignal::received()) {
            relay.carry(std::chrono::steady_clock::now());
            std::this_thread::sleep_for(std::chrono::milliseconds{1});
        }
        return 0;
    } catch (const std::invalid_argument& error) {
        std::fprintf(stderr, "%s\nUsage: %s\n", error.what(), kUsage);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
    }
    return 2;
}
