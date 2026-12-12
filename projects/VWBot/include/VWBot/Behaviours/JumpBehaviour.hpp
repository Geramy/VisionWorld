#pragma once

#include <VWBot/Behaviours/CircleBehaviour.hpp>
#include <VWBot/Behaviours/IBotBehaviour.hpp>
#include <VWShared/Movement/JumpArc.hpp>

#include <cmath>

namespace vw::bot {

/// Walks in a circle and jumps now and then.
class JumpBehaviour : public IBotBehaviour<JumpBehaviour> {
public:
    static constexpr bool kBreaksRules = false;
    static constexpr float kSecondsBetweenJumps = 3.0F;

    explicit JumpBehaviour(float radius_metres) : walk_(radius_metres) {}

private:
    friend class IBotBehaviour<JumpBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds) {
        since_jump_ = std::fmod(since_jump_ + seconds, kSecondsBetweenJumps);
        return walk_.step(seconds);
    }

    [[nodiscard]] float do_height() const {
        return std::fmax(JumpArc::height_at(since_jump_, 1.0F), 0.0F);
    }

    CircleBehaviour walk_;
    /// Counts from the last jump. The first one comes after one round of waiting.
    float since_jump_ = 1.0F;
};

}  // namespace vw::bot
