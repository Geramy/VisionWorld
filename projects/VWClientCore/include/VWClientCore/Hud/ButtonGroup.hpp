#pragma once

#include <VWClientCore/Hud/RoundButton.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Round buttons next to each other. A look between two of them means the nearer one.
class ButtonGroup {
public:
    using Place = std::optional<RoundTarget>;

    explicit ButtonGroup(std::size_t count) : buttons_(count) {}

    /// Call once a frame, before anyone else reads the pinches. Tells which one the player
    /// pinched, for short or long. `places` has one for each button, empty while it is
    /// hidden, and `beside` is something else round near them.
    [[nodiscard]] std::optional<std::size_t> update(PinchClaims& pinches,
                                                    std::span<const Place> places,
                                                    const Place& beside, float seconds);

    /// One whose pinch did nothing in the last update(), and why.
    struct Missed {
        std::size_t number = 0;
        RoundButton::Ignored why{};
    };
    [[nodiscard]] std::optional<Missed> missed() const;

    /// From 0 to 1, so that a button is seen to go down and come up again.
    [[nodiscard]] float pressed(std::size_t number) const { return buttons_[number].pressed; }

private:
    struct One {
        RoundButton button;
        float pressed = 0.0F;
    };

    std::vector<One> buttons_;
};

}  // namespace vw::client
