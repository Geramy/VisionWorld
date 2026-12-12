#include <VWClient/Net/SocketDoor.hpp>

#include <stdexcept>
#include <string>
#include <utility>

namespace vw::client {

SocketDoor::SocketDoor(std::vector<ServerAddress> addresses) : addresses_(std::move(addresses)) {}

SocketDoor::Transport SocketDoor::open() {
    constexpr std::chrono::seconds kTimeout{2};
    std::string problem;
    for (const auto& address : addresses_) {
        try {
            return Transport::connect(address.host, address.port, kTimeout);
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    throw std::runtime_error(problem);
}

}  // namespace vw::client
