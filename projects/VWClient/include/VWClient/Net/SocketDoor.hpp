#pragma once

#include <VWClientCore/Net/ServerAddress.hpp>
#include <VWClientCore/Net/SocketVisitor.hpp>

#include <stop_token>
#include <string>
#include <vector>

namespace vw::client {

/// Connects straight to a server whose address is known, such as one in the own network.
class SocketDoor {
public:
    using Transport = SocketVisitor;

    /// There must be at least one. See SocketVisitor for `test_person`.
    SocketDoor(std::vector<ServerAddress> addresses, std::string test_person);

    /// Tries the addresses in order. Throws std::runtime_error when none answers.
    /// For any thread.
    [[nodiscard]] Transport open(const std::stop_token& stop = {});

    /// A NexusDoor does something then. Here nothing is open between visits.
    void sleep() {}

    /// A person of the settings page stays. There is nothing else that could be left, so
    /// this is always true.
    static bool forget_person() { return true; }

private:
    std::vector<ServerAddress> addresses_;
    std::string test_person_;
};

}  // namespace vw::client
