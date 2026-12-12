#pragma once

#include <VWShared/Net/LoopbackTransport.hpp>

#include <memory>
#include <string>
#include <utility>

namespace vw::net {

/// Joins any number of peers in memory, for tests and for a client and server
/// in one process. Not thread-safe.
class LoopbackNetwork {
public:
    /// A peer that others reach as `id`. It leaves the network when destroyed.
    /// `origin` is what others are told by origin_of().
    [[nodiscard]] LoopbackTransport attach(PeerId id, std::string origin = {});

private:
    std::shared_ptr<LoopbackTransport::Directory> directory_ =
        std::make_shared<LoopbackTransport::Directory>();
};

}  // namespace vw::net
