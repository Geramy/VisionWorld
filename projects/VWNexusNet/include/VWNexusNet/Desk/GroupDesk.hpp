#pragma once

#include <VWNexusNet/Desk/CodeDesk.hpp>
#include <VWNexusNet/Desk/DeskServer.hpp>
#include <VWNexusNet/Group/GroupOwner.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace vw::nexus {

/// All that the owner of the group does: it lets people in and puts them out.
/// Running a world is another job, for this process or for others.
class GroupDesk {
public:
    struct Options {
        std::string address;
        std::uint16_t port;
        std::filesystem::path bans;
        CodePlaces::Limits limits;
    };

    /// Throws std::runtime_error when it cannot open.
    GroupDesk(const NexusClient& client, const lnsdk::Identity& owner, const Options& options);

    /// Puts out everyone on the list of bans, which may change at any time. Returns
    /// who they were. Throws std::runtime_error when the list cannot be read.
    std::vector<PublicKey> apply_bans();

    [[nodiscard]] std::uint16_t port() const { return server_.port(); }

private:
    std::filesystem::path bans_;
    GroupOwner owner_;
    CodeDesk desk_;
    DeskServer server_;
};

}  // namespace vw::nexus
