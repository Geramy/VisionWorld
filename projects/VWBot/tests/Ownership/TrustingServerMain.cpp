#include "../Speed/TownPlanner.hpp"
#include "TrustingTransport.hpp"

#include <VWServer/App/ServeLoop.hpp>
#include <VWServer/App/ServerOptions.hpp>
#include <VWServer/Ownership/LandKeeping.hpp>
#include <VWShared/Core/FreedMemory.hpp>
#include <VWShared/Core/OpenFileLimit.hpp>
#include <VWShared/Core/StopSignal.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr std::string_view kThings = "things";
constexpr std::string_view kEachSecond = "each-second";

/// Throws where a stranger could come in, or harm land that someone cares about.
void check_is_harmless(const vw::server::ServerOptions& options, std::uint32_t things) {
    const auto addresses = vw::net::SocketAddress::resolve(options.listen_address, options.port);
    if (!std::ranges::all_of(addresses, &vw::net::SocketAddress::is_private)) {
        throw std::invalid_argument("this server believes everyone, so it listens only on an "
                                    "address of this machine or of a home network");
    }
    const auto has_database =
        std::getenv("VW_DATABASE") != nullptr || std::getenv("VW_DATABASE_FILE") != nullptr;
    if (has_database && !std::ranges::all_of(addresses, &vw::net::SocketAddress::is_loopback)) {
        throw std::invalid_argument("this server believes everyone, so it uses a database only "
                                    "when nobody but this machine can reach it");
    }
    if (has_database && things > 0) {
        throw std::invalid_argument("--things would fill the database with rubbish");
    }
}

/// Fills the land around the start with as many things as it may carry, before anybody comes.
template <typename Store>
void build_up(Store& store, const vw::wire::WorldPosition& start, std::uint32_t things) {
    const vw::land::CityGrid around{vw::land::CityPlace::facing_north(start)};
    vw::bot::TownPlanner planner{store, around};
    planner.settle(1);
    planner.build(around.at(0, 0), vw::land::Tile::kPerSide);
    planner.furnish(things);
    std::printf("%u things are built around the start\n", things);
}

}  // namespace

/// A server for tests that believes everyone who says who they are. It takes the options of
/// vw_server, `--things 25600` for things all over the land around the start, to load it, and
/// `--each-second 1000` for how many of them a person may place or take away.
int main(int argc, char** argv) {
    try {
        vw::StopSignal::listen();
        vw::OpenFileLimit::raise();
        vw::FreedMemory::goes_back();
        const std::span<const char* const> arguments{argv + 1, static_cast<std::size_t>(argc - 1)};
        std::vector<std::string_view> names{vw::server::ServerOptions::kNames};
        names.insert(names.end(), {kThings, kEachSecond});
        const vw::CommandLine line{arguments, names};
        const auto options = vw::server::ServerOptions::from(line);
        const auto things = line.number<std::uint32_t>(kThings, 0);
        check_is_harmless(options, things);
        auto rules = options.rules();
        if (const auto each_second = line.number(kEachSecond, 0U); each_second > 0) {
            rules.ownership.building.time_per_request = std::chrono::milliseconds{1'000 / each_second};
        }
        auto sockets = vw::net::SocketTransport::listen(options.listen_address, options.port,
                                                        rules.max_connections());
        const auto ready = "Listening on " + options.listen_address + ":" +
                           std::to_string(sockets.port());
        std::puts("FOR TESTS ONLY: believes everyone who says who they are");
        std::fflush(stdout);
        vw::bot::TrustingTransport transport{std::move(sockets)};
        vw::server::LandKeeping::with_store([&](auto stores) {
            if (things > 0) {
                build_up(*stores.land, rules.spawn, things);
            }
            vw::server::ServeLoop::run(transport, rules, std::move(stores), ready);
        });
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 2;
    }
}
