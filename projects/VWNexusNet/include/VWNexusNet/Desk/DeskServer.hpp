#pragma once

#include <VWNexusNet/Desk/CodeDesk.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <thread>

namespace httplib {
class SSLServer;
}

namespace vw::nexus {

/// Answers apps that want a code, over HTTPS. It is the only thing that people
/// outside the network can reach, so it can do nothing else.
class DeskServer {
public:
    /// Port 0 picks a free one. `desk` must outlive this. Throws
    /// std::runtime_error when it cannot listen.
    DeskServer(CodeDesk& desk, const lnsdk::Identity& owner, const std::string& address,
               std::uint16_t port);
    ~DeskServer();

    DeskServer(const DeskServer&) = delete;
    DeskServer& operator=(const DeskServer&) = delete;

    [[nodiscard]] std::uint16_t port() const { return port_; }

private:
    std::unique_ptr<httplib::SSLServer> server_;
    std::uint16_t port_ = 0;
    std::jthread thread_;
};

}  // namespace vw::nexus
