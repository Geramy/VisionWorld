#pragma once

#include <VWClientCore/Net/ServerAddress.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <vector>

namespace vw::client {

/// Connects straight to a server whose address is known.
class SocketDoor {
public:
    using Transport = net::SocketTransport;

    /// There must be at least one.
    explicit SocketDoor(std::vector<ServerAddress> addresses);

    /// Tries the addresses in order. Throws std::runtime_error when none answers.
    /// For any thread.
    [[nodiscard]] Transport open();

private:
    std::vector<ServerAddress> addresses_;
};

}  // namespace vw::client
