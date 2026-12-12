#pragma once

#include <VWShared/Net/SocketAddress.hpp>

#include <chrono>

namespace vw::net {

/// Owns one socket that never makes the caller wait.
class Socket {
public:
    /// `type` is SOCK_STREAM or SOCK_DGRAM. Throws std::system_error.
    [[nodiscard]] static Socket open(int family, int type);

    /// Takes over a descriptor from the system.
    explicit Socket(int descriptor);
    ~Socket();
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    [[nodiscard]] int descriptor() const { return descriptor_; }

    /// Throws std::system_error when the address is taken or not of this machine.
    void bind(const SocketAddress& address);
    [[nodiscard]] SocketAddress local_address() const;

    /// Options are wishes: a system that refuses one still has a working socket.
    void set_option(int level, int option, int value);

    /// Waits for `events` of poll(2). May return early.
    void wait_for(short events, std::chrono::milliseconds timeout) const;

private:
    int descriptor_;
};

}  // namespace vw::net
