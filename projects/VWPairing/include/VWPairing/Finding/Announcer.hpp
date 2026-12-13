#pragma once

#include <VWPairing/Crypto/ICrypto.hpp>
#include <VWPairing/Finding/DnsTask.hpp>
#include <VWPairing/Finding/HomeAddress.hpp>

#include <string>

namespace vw::pairing {

/// Says on the local network that these glasses are there. Neither the name of the service nor
/// that of its host is the device's own, which often carries the name of its owner.
class Announcer {
public:
    static constexpr const char* kService = "_visionworld._tcp";
    /// The only entry of the text record.
    static constexpr const char* kKey = "v";

    /// `said` is an Announcement, `name` random letters that change with it. False when the
    /// system refuses.
    bool say(View said, const std::string& name, std::uint16_t port);
    void stop();
    void advance() { task_.advance(); }

    [[nodiscard]] bool is_saying() const { return task_.is_running(); }
    /// Whether the network changed since, so that it has to be said again.
    [[nodiscard]] bool is_outdated() const { return HomeAddress::all() != addresses_; }

private:
    [[nodiscard]] bool register_addresses(const std::string& host);

    DnsTask task_;
    /// Shares the connection of `task_` and ends with it.
    DNSServiceRef service_ = nullptr;
    std::vector<HomeAddress> addresses_;
};

}  // namespace vw::pairing
