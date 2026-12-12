#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Input/HeadTracker.hpp>

namespace vw::client {

/// Pretends to be the player, because the simulator has no hands and a head that
/// does not move. Launch with "-ScriptedWalk YES" to hop, turn to the east, run from
/// the hill to the beach while hopping and looking around, try to walk into the sea
/// and look back.
class ScriptedWalk {
public:
    /// `hands` and `head` must outlive the walk.
    ScriptedWalk(HandReader& hands, HeadTracker& head);

    void advance(float seconds);

private:
    void move_hand(float seconds);

    HandReader& hands_;
    HeadTracker& head_;
    bool is_on_;
    float now_ = 0.0F;
    float yaw_ = 0.0F;
    float next_report_at_ = 0.0F;
};

}  // namespace vw::client
