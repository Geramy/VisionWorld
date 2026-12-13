#pragma once

#include <VWShared/Net/Socket.hpp>

#include <poll.h>

#include <cstddef>
#include <vector>

namespace vw::net {

/// Finds out with one question to the system which of many sockets have something to read.
/// Trying each of them alone costs the same for those that are silent.
class ReadySockets {
public:
    void clear() { entries_.clear(); }
    void add(const Socket& socket) { entries_.push_back({socket.descriptor(), POLLIN, 0}); }
    void look();

    /// In the order of add(). Also true for one that is closed or broken.
    [[nodiscard]] bool is_ready(std::size_t index) const { return entries_[index].revents != 0; }

private:
    std::vector<pollfd> entries_;
};

}  // namespace vw::net
