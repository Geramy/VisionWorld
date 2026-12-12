#pragma once

#include <VWSchemas/common/Space_generated.h>

namespace vw::bot {

/// CRTP base of every way a bot can act. Derived provides:
///   static constexpr bool kBreaksRules;
///   wire::Vec3 do_step(float seconds);
template <typename Derived>
class IBotBehaviour {
public:
    /// How far to move over the next `seconds`, in metres.
    [[nodiscard]] wire::Vec3 step(float seconds) {
        return static_cast<Derived&>(*this).do_step(seconds);
    }

    /// True when the server should refuse what this bot does.
    [[nodiscard]] static constexpr bool breaks_rules() { return Derived::kBreaksRules; }

protected:
    IBotBehaviour() = default;
    ~IBotBehaviour() = default;
    IBotBehaviour(const IBotBehaviour&) = default;
    IBotBehaviour& operator=(const IBotBehaviour&) = default;
};

}  // namespace vw::bot
