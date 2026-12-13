#pragma once

#include <VWClientCore/Net/ServerAddress.hpp>
#include <VWClientCore/Net/SocketVisitor.hpp>

#include <string>
#include <vector>

namespace vw::client {

/// Connects straight to a server whose address is known: the public test world, or one in
/// the own network.
class SocketDoor {
public:
    using Transport = SocketVisitor;

    /// There must be at least one. See SocketVisitor for `test_person`,
    /// which the public test world is not told.
    SocketDoor(std::vector<ServerAddress> addresses, std::string test_person);

    /// Tries the addresses in order. Throws std::runtime_error when none answers.
    /// For any thread.
    [[nodiscard]] Transport open();

    /// A NexusDoor does something then. Here a new visit opens new sockets.
    void sleep() {}
    void wake() {}

    /// The next visit is by someone new. A person of the settings page stays. There is
    /// nothing else that could be left, so this is always true.
    static bool forget_person();

private:
    std::vector<ServerAddress> addresses_;
    std::string test_person_;
};

}  // namespace vw::client
