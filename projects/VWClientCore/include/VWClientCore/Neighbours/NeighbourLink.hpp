#pragma once

#include <VWClientCore/Neighbours/MuteList.hpp>
#include <VWClientCore/Threads/LatestValue.hpp>
#include <VWClientCore/Threads/Mailbox.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Ids.hpp>

#include <atomic>
#include <set>
#include <utility>
#include <vector>

namespace vw::client {

/// Between the network thread, which talks to the server, and the one that looks after
/// voices and movements. See NeighbourErrand and ServedPeerLink.
struct NeighbourLink {
    /// What somebody sent, or what is for them.
    using Frame = std::pair<PlayerId, ByteBuffer>;
    /// A fifth of a second when everybody speaks and moves.
    using Frames = Mailbox<Frame, 128>;

    Frames to_neighbours;
    Frames from_neighbours;
    /// From the server.
    LatestValue<std::vector<PlayerId>> neighbours;
    MuteList mutes;
    /// Those of the neighbours whom the player does not want to hear.
    LatestValue<std::set<PlayerId>> muted;
    /// The player's wish, for the server.
    std::atomic<bool> is_microphone_on{false};
    /// From the network.
    std::atomic<bool> is_in_world{false};
    /// Whether nobody can listen on the way to the server. Voices only go there if so.
    std::atomic<bool> keeps_private{false};
};

}  // namespace vw::client
