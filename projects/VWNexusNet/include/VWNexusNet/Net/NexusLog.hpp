#pragma once

namespace vw::nexus {

/// What the Nexus SDK writes to the log.
class NexusLog {
public:
    /// Leaves only what ends the program. The rest names keys and addresses of
    /// players.
    static void silence();
};

}  // namespace vw::nexus
