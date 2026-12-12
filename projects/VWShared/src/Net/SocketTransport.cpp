#include <VWShared/Net/SocketTransport.hpp>

#include <VWShared/Net/LinkHandshake.hpp>

#include <stdexcept>
#include <utility>

namespace vw::net {

SocketTransport SocketTransport::listen(const std::string& address, std::uint16_t port,
                                        std::size_t max_clients, const LinkTimes& times) {
    // A port that is free for TCP may be taken for UDP. When any port will do,
    // another one is worth a try.
    constexpr int kAttempts = 16;
    const auto where = SocketAddress::resolve(address, port).front();
    for (auto attempt = 1;; ++attempt) {
        try {
            TcpListener listener{where};
            auto udp = UdpSocket::bound_to(where.with_port(listener.port()));
            return {std::move(udp), std::move(listener), max_clients, times};
        } catch (const std::runtime_error& error) {
            if (port != 0 || attempt == kAttempts) {
                throw std::runtime_error("cannot listen on " + address + ":" +
                                         std::to_string(port) + ": " + error.what());
            }
        }
    }
}

SocketTransport SocketTransport::connect(const std::string& address, std::uint16_t port,
                                         std::chrono::milliseconds timeout,
                                         const LinkTimes& times) {
    using Clock = std::chrono::steady_clock;
    const auto deadline = Clock::now() + timeout;
    const auto server = address + ":" + std::to_string(port);
    const auto candidates = SocketAddress::resolve(address, port);
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        // An address that swallows everything must leave time for the next one.
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline -
                                                                                Clock::now());
        const auto share = left / static_cast<std::chrono::milliseconds::rep>(candidates.size() - i);
        if (auto link = LinkHandshake::with(candidates[i], share)) {
            SocketTransport transport{UdpSocket::towards(candidates[i]), std::move(*link),
                                      candidates[i], times};
            transport.await_server(server, deadline);
            return transport;
        }
    }
    throw std::runtime_error("no server answers at " + server);
}

}  // namespace vw::net
