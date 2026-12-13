#include <VWClient/Net/SocketDoor.hpp>

#ifdef VW_WITH_PUBLIC_WORLD
#include <VWClient/Debug/StartupLog.hpp>
#include <VWPublicWorld/Person/TestPersonKeychain.hpp>
#endif

#include <stdexcept>
#include <utility>

namespace vw::client {
#ifdef VW_WITH_PUBLIC_WORLD
namespace {

/// The public test world knows people by a secret. Without one they are a guest there.
std::optional<PersonProof> test_world_person() {
    try {
        return publicworld::TestPersonKeychain::load_or_create().proof();
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
        return std::nullopt;
    }
}

}  // namespace
#endif

SocketDoor::SocketDoor(std::vector<ServerAddress> addresses, std::string test_person)
    : addresses_(std::move(addresses)), test_person_(std::move(test_person)) {}

SocketDoor::Transport SocketDoor::open() {
    constexpr std::chrono::seconds kTimeout{2};
    std::string problem;
    for (const auto& address : addresses_) {
        try {
            auto connection = net::SocketTransport::connect(address.host, address.port, kTimeout);
#ifdef VW_WITH_PUBLIC_WORLD
            const auto server = connection.address_of(net::SocketTransport::kServer);
            if (server && !server->is_private()) {
                return {std::move(connection), test_world_person()};
            }
#endif
            return {std::move(connection), test_person_};
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    throw std::runtime_error(problem);
}

bool SocketDoor::forget_person() {
#ifdef VW_WITH_PUBLIC_WORLD
    try {
        publicworld::TestPersonKeychain::forget();
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
    }
#endif
    return true;
}

}  // namespace vw::client
