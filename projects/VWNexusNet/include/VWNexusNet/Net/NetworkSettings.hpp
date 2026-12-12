#pragma once

#include <VWShared/Core/CommandLine.hpp>

#include <cstdint>
#include <string>

namespace vw::nexus {

/// Which Nexus network to join. The app and the server have the same ones.
struct NetworkSettings {
    static constexpr const char* kUsage =
        "       [--nexus-domain lemonade-nexus.io] [--nexus-region us-west]\n"
        "       [--nexus-server host, instead of the region's] [--nexus-port 9100]\n"
        "       [--nexus-key key that the network is recognised by]\n"
        "       [--nexus-ca file with the certificates to trust]";

    [[nodiscard]] static NetworkSettings from(const CommandLine& line) {
        const NetworkSettings usual;
        return {line.text("nexus-domain", usual.domain), line.text("nexus-region", usual.region),
                line.text("nexus-server", ""),
                line.number<std::uint16_t>("nexus-port", usual.port), line.text("nexus-key", ""),
                line.text("nexus-ca", "")};
    }

    std::string domain = "lemonade-nexus.io";
    std::string region = "us-west";
    /// Empty asks the SDK for the servers of the region.
    std::string server;
    std::uint16_t port = 9100;
    /// The Genesis key. Empty trusts what several servers of the network agree on
    /// the first time.
    std::string genesis_key;
    /// Empty trusts what the system does.
    std::string ca_file;
};

}  // namespace vw::nexus
