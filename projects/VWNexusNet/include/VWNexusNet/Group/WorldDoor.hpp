#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Group/WorldGroup.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::nexus {

/// A player's whole way from nothing but an app to a world server. Nobody types a
/// code or an address.
class WorldDoor {
public:
    static constexpr std::uint16_t kWorldPort = 7777;

    WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
              const NexusSession::Device& device);

    /// Takes seconds the first time. Throws std::runtime_error with the reason; try
    /// again later, see Backoff. May be called for several visits at once, but from
    /// one thread. Without a `person` the player is a guest. A server of another version
    /// is taken only when there is none of the version of this app.
    [[nodiscard]] NexusTransport open(const std::optional<lnsdk::Identity>& person = {});

    /// See NexusSession.
    void sleep() { session_.sleep(); }
    void wake() { session_.wake(); }

private:
    [[nodiscard]] std::vector<WorldGroup::Candidate> in_order(
        std::vector<WorldGroup::Candidate> servers) const;

    NexusSession session_;
    DeskSettings desk_;
};

}  // namespace vw::nexus
