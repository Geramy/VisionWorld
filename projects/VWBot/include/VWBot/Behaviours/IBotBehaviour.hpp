#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <optional>

namespace vw::bot {

/// CRTP base of every way a bot can act. Derived provides:
///   static constexpr bool kBreaksRules;
///   wire::Vec3 do_step(float seconds);
///   float do_height() const;    // only if it ever leaves the ground
///   void do_is_at(const wire::Vec3& from_middle);    // only if it minds where it is
///   std::optional<float> do_yaw() const;    // only if it turns while it stands
///   bool do_is_around_start() const;    // only if its middle is the start of the world
template <typename Derived>
class IBotBehaviour {
public:
    /// How far to move over the next `seconds`, in metres.
    [[nodiscard]] wire::Vec3 step(float seconds) {
        return static_cast<Derived&>(*this).do_step(seconds);
    }

    /// Tells before each step where it is, seen from its middle. That is where it arrived, or
    /// else the start of the world.
    void is_at(const wire::Vec3& from_middle) { static_cast<Derived&>(*this).do_is_at(from_middle); }
    [[nodiscard]] bool is_around_start() const { return static_cast<const Derived&>(*this).do_is_around_start(); }

    /// Which way it wants to look while it stands. Empty when that does not matter.
    [[nodiscard]] std::optional<float> yaw() const { return static_cast<const Derived&>(*this).do_yaw(); }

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
    static void do_is_at(const wire::Vec3&) {}
    [[nodiscard]] static std::optional<float> do_yaw() { return std::nullopt; }
    [[nodiscard]] static bool do_is_around_start() { return false; }
};

}  // namespace vw::bot
