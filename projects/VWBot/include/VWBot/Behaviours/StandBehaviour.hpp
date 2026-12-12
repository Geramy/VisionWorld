#pragma once

#include <VWBot/Behaviours/IBotBehaviour.hpp>

namespace vw::bot {

/// Stays where it is.
class StandBehaviour : public IBotBehaviour<StandBehaviour> {
public:
    static constexpr bool kBreaksRules = false;

    StandBehaviour() = default;

private:
    friend class IBotBehaviour<StandBehaviour>;

    [[nodiscard]] wire::Vec3 do_step(float) { return {}; }
};

}  // namespace vw::bot
