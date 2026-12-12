#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

namespace vw::bot {

/// A cheater. It keeps jumping further than anyone can run.
class TeleportBehaviour : public IBotBehaviour<TeleportBehaviour> {
public:
    static constexpr bool kBreaksRules = true;
    static constexpr float kJumpMetres = 500.0F;
    static constexpr float kSecondsBetweenJumps = 2.0F;

    TeleportBehaviour() = default;

private:
    friend class IBotBehaviour<TeleportBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float seconds) {
        seconds_left_ -= seconds;
        if (seconds_left_ > 0.0F) {
            return {};
        }
        seconds_left_ = kSecondsBetweenJumps;
        return {kJumpMetres, 0.0F, 0.0F};
    }

    float seconds_left_ = 0.5F;
};

}  // namespace vw::bot
