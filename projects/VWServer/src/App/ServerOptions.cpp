#include <VWServer/App/ServerOptions.hpp>

#include <VWShared/Net/SocketAddress.hpp>

#include <algorithm>
#include <stdexcept>

namespace vw::server {

ServerOptions ServerOptions::from(const CommandLine& line) {
    const auto test = line.text("unencrypted-test", "no");
    if (test != "yes" && test != "no") {
        throw std::invalid_argument("--unencrypted-test is yes or no");
    }
    ServerOptions options{line.text("listen", "127.0.0.1"),
                          line.number<std::uint16_t>("port", 7777),
                          line.number<std::uint16_t>("max-players", 256), 0,
                          OwnershipOptions::from(line), PlanetOptions::from(line)};
    const auto addresses = net::SocketAddress::resolve(options.listen_address, options.port);
    // All programs on this machine have the same address.
    const auto is_local = std::ranges::all_of(addresses, &net::SocketAddress::is_loopback);
    const std::uint16_t per_device = is_local ? 0 : 4;
    options.connections_per_device =
        line.number<std::uint16_t>("connections-per-device", per_device);
    if (test == "no" && !is_local) {
        throw std::invalid_argument("this server encrypts nothing, so it does not listen on " +
                                    options.listen_address +
                                    ". Use vw_server_nexus, or --unencrypted-test yes for a test");
    }
    return options;
}

WorldRules ServerOptions::rules() const {
    WorldRules rules{.spawn = planet.start,
                     .arrival = planet.arrival,
                     .max_players = max_players,
                     .connections_per_device = connections_per_device,
                     .ownership = ownership};
    rules.land = planet.land;
    return rules;
}

}  // namespace vw::server
