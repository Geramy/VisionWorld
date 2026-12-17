#include <VWShared/Net/ReadySockets.hpp>

#include <cerrno>

namespace vw::net {

void ReadySockets::look() {
#ifdef _WIN32
    if (entries_.empty()) { return; }
    if (::WSAPoll(entries_.data(), static_cast<ULONG>(entries_.size()), 0) < 0) {
        for (auto& entry : entries_) {
            entry.revents = POLLIN;
        }
    }
#else
    while (::poll(entries_.data(), static_cast<nfds_t>(entries_.size()), 0) < 0) {
        if (errno != EINTR) {
            // Then each is tried.
            for (auto& entry : entries_) {
                entry.revents = POLLIN;
            }
            return;
        }
    }
#endif
}

}  // namespace vw::net
