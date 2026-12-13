#pragma once

#include <cstdint>

namespace vw::client {

/// Has a newcomer try out the two things that they need in the world: to walk, and to open
/// the menu. It never holds anybody up: whoever does something else is left alone soon.
class FirstSteps {
public:
    enum class Step : std::uint8_t { None, Walk, OpenMenu, Done };

    /// Enough to have understood it.
    static constexpr float kMetres = 4.0F;
    static constexpr double kPatience = 45.0;
    static constexpr double kFarewell = 5.0;

    /// With the next advance().
    void begin() { wants_to_begin_ = true; }
    void end() { *this = {}; }

    /// `metres_walked` only grows, and `now` is in seconds.
    void advance(float metres_walked, bool is_menu_open, double now);

    /// What to tell them.
    [[nodiscard]] Step step() const { return step_; }

private:
    void go_to(Step step, double now);

    Step step_ = Step::None;
    bool wants_to_begin_ = false;
    bool knows_menu_ = false;
    float metres_before_ = 0.0F;
    double since_ = 0.0;
};

}  // namespace vw::client
