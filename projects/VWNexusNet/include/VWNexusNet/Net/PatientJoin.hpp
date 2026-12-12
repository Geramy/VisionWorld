#pragma once

#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>

#include <functional>
#include <string>

namespace vw::nexus {

/// Keeps trying to join the network, less and less often.
class PatientJoin {
public:
    /// Null when `should_stop` said so before it worked. `on_failure` gets the
    /// reason of each failure.
    [[nodiscard]] static NexusClient run(
        NexusSession& session, const std::function<bool()>& should_stop,
        const std::function<void(const std::string& reason)>& on_failure);
};

}  // namespace vw::nexus
