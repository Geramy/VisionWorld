#include <VWShared/Net/ReadySockets.hpp>

#include <cerrno>

namespace vw::net {

void ReadySockets::look() {
    while (::poll(entries_.data(), static_cast<nfds_t>(entries_.size()), 0) < 0) {
        if (errno != EINTR) {
            // Then each is tried.
            for (auto& entry : entries_) {
                entry.revents = POLLIN;
            }
            return;
        }
    }
}

}  // namespace vw::net
