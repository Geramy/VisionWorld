#pragma once

#include <VWNexusNet/Keeper/KeeperRequest.hpp>

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>

namespace vw::nexus {

/// How the desk and the world server ask the keeper of the group.
class KeeperClient {
public:
    /// `timeout` is for a whole answer. The keeper may have to ask the network.
    KeeperClient(std::filesystem::path path, std::chrono::milliseconds timeout)
        : path_(std::move(path)), timeout_(timeout) {}

    /// Nothing when the keeper says no, or nothing at all.
    [[nodiscard]] std::optional<std::string> ask(const KeeperRequest& request) const;

    /// As ask(), but throws std::runtime_error that names `what` was not given.
    [[nodiscard]] std::string require(const KeeperRequest& request, const char* what) const;

private:
    std::filesystem::path path_;
    std::chrono::milliseconds timeout_;
};

}  // namespace vw::nexus
