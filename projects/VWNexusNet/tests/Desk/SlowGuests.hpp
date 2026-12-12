#pragma once

#include <VWShared/Net/Socket.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

namespace vw::nexus::test {

/// Connections that begin a TLS greeting and then send one byte after the other,
/// so that they are never silent and never done.
class SlowGuests {
public:
    SlowGuests(std::uint16_t port, std::size_t count);

    /// How many the server has not closed yet.
    [[nodiscard]] std::size_t count_open() const { return open_; }

private:
    void dribble(const std::stop_token& stop);

    std::vector<net::Socket> guests_;
    std::atomic<std::size_t> open_;
    std::jthread thread_;
};

}  // namespace vw::nexus::test
