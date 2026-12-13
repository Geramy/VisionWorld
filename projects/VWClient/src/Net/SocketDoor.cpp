#include <VWClient/Net/SocketDoor.hpp>

#include <stdexcept>
#include <utility>

namespace vw::client {

SocketDoor::SocketDoor(std::vector<ServerAddress> addresses, std::string test_person)
    : addresses_(std::move(addresses)), test_person_(std::move(test_person)) {}

SocketDoor::Transport SocketDoor::open(const std::stop_token& /*stop*/) {
    constexpr std::chrono::seconds kTimeout{2};
    std::string problem;
    for (const auto& address : addresses_) {
        try {
            auto connection = net::SocketTransport::connect(address.host, address.port, kTimeout);
            return {std::move(connection), test_person_};
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    throw std::runtime_error(problem);
}

}  // namespace vw::client
