#pragma once

#include <VWShared/Net/Socket.hpp>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <poll.h>
#endif

#include <cstddef>
#include <vector>

namespace vw::net {

/// Finds out with one question to the system which of many sockets have something to read.
/// Trying each of them alone costs the same for those that are silent.
class ReadySockets {
public:
    void clear() { entries_.clear(); }
    void add(const Socket& socket) {
#ifdef _WIN32
        entries_.push_back({static_cast<SOCKET>(socket.descriptor()), POLLIN, 0});
#else
        entries_.push_back({socket.descriptor(), POLLIN, 0});
#endif
    }
    void look();

    /// In the order of add(). Also true for one that is closed or broken.
    [[nodiscard]] bool is_ready(std::size_t index) const { return entries_[index].revents != 0; }

private:
#ifdef _WIN32
    std::vector<WSAPOLLFD> entries_;
#else
    std::vector<pollfd> entries_;
#endif
};

}  // namespace vw::net
