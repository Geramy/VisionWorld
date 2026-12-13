#include <VWShared/Net/PeerLink.hpp>

#include <cstdio>

namespace vw::net {

void PeerLink::report_refusal(const SocketAddress& from) {
    if (!has_reported_) {
        std::fprintf(stderr, "refused: %s sent datagrams for the connection of %s\n",
                     from.host().c_str(), tcp_peer_.host().c_str());
        has_reported_ = true;
    }
}

}  // namespace vw::net
