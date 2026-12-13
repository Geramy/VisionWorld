#pragma once

namespace vw::client {

/// What became of the wish to walk in one frame, for the log.
struct WalkFacts {
    /// How far it took the player.
    float metres = 0.0F;
    /// Whether the hands, sticks or keys asked to go anywhere.
    bool is_asked = false;
    /// They are on the way to another place, in the dark.
    bool is_travelling = false;
    /// The server put them somewhere else.
    bool was_put_back = false;
};

}  // namespace vw::client
