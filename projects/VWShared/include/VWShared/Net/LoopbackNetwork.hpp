#pragma once

#include <VWShared/Net/LoopbackTransport.hpp>

#include <memory>

namespace vw::net {

/// Joins any number of peers in memory, for tests and for a client and server
/// in one process. Not thread-safe.
class LoopbackNetwork {
public:
    /// A peer that others reach as `id`. It leaves the network when destroyed.
    [[nodiscard]] LoopbackTransport attach(PeerId id);

private:
    std::shared_ptr<LoopbackTransport::Directory> directory_ =
        std::make_shared<LoopbackTransport::Directory>();
};

}  // namespace vw::net
