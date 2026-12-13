#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>

#include <deque>
#include <map>
#include <memory>
#include <set>
#include <utility>

namespace vw::net {

/// Where the players of one process find each other.
class PeerStreet {
private:
    friend class LoopbackPeerLink;

    struct Home {
        std::set<PlayerId> neighbours;
        std::deque<std::pair<PlayerId, ByteBuffer>> inbox;
    };

    std::map<PlayerId, std::weak_ptr<Home>> homes_;
};

}  // namespace vw::net
