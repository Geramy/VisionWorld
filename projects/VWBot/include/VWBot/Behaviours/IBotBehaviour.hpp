#pragma once

#include <VWSchemas/common/Space_generated.h>

namespace vw::bot {

/// CRTP base of every way a bot can act. Derived provides:
///   static constexpr bool kBreaksRules;
///   wire::Vec3 do_step(float seconds);
///   float do_height() const;    // only if it ever leaves the ground
///   void do_went(const wire::Vec3& offset);    // only if it minds where it is
template <typename Derived>
class IBotBehaviour {
public:
    /// How far to move over the next `seconds`, in metres.
    [[nodiscard]] wire::Vec3 step(float seconds) {
        return static_cast<Derived&>(*this).do_step(seconds);
    }

    /// Tells where the last step really led, as others may be in the way.
    void went(const wire::Vec3& offset) { static_cast<Derived&>(*this).do_went(offset); }

    /// How far above the ground it is after the last step, in metres.
    [[nodiscard]] float height() const { return static_cast<const Derived&>(*this).do_height(); }

    /// True when the server should refuse what this bot does.
    [[nodiscard]] static constexpr bool breaks_rules() { return Derived::kBreaksRules; }

protected:
    IBotBehaviour() = default;
    ~IBotBehaviour() = default;
    IBotBehaviour(const IBotBehaviour&) = default;
    IBotBehaviour& operator=(const IBotBehaviour&) = default;

    [[nodiscard]] static float do_height() { return 0.0F; }
    static void do_went(const wire::Vec3&) {}
};

}  // namespace vw::bot
