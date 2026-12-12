#pragma once

#include <VWNexusNet/Desk/GroupDesk.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>

#include <thread>

namespace vw::nexus {

/// Keeps the server in the network and banned players out of the group, on a
/// thread of its own, as both may take seconds.
class Housekeeping {
public:
    /// Both must outlive this, and nobody else may use `session` meanwhile.
    Housekeeping(NexusSession& session, GroupDesk& desk);

private:
    static void run(const std::stop_token& stop, NexusSession& session, GroupDesk& desk);

    std::jthread thread_;
};

}  // namespace vw::nexus
