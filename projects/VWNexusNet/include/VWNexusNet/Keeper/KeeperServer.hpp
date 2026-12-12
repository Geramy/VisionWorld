#pragma once

#include <VWNexusNet/Keeper/KeeperRequest.hpp>
#include <VWNexusNet/Keeper/KeeperRights.hpp>

#include <VWShared/Net/Socket.hpp>

#include <filesystem>
#include <functional>
#include <string>
#include <thread>

namespace vw::nexus {

/// Listens for other programs on this machine, and for nobody else. They are few and
/// take turns, each with a moment to say what it wants.
class KeeperServer {
public:
    /// Gets only requests that the rights allow. Empty for no.
    using Answer = std::function<std::string(const KeeperRequest&)>;

    /// Throws std::runtime_error when it cannot listen at `path`.
    KeeperServer(const std::filesystem::path& path, const KeeperRights& rights, Answer answer);

private:
    void work(const std::stop_token& stop);
    void serve(const net::Socket& connection);

    KeeperRights rights_;
    Answer answer_;
    net::Socket listener_;
    std::jthread thread_;
};

}  // namespace vw::nexus
