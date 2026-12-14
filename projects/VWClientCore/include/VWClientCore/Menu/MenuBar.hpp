#pragma once

#include <VWClientCore/Hud/ButtonGroup.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// The menu along the bottom of the view. At rest only its first button is there. A pinch on
/// that lets the others slide out of it, and one more pinch opens a page. It folds again by
/// the first button, by a pinch beside it, or when nobody looks for a while. It takes only
/// pinches on its buttons; all others go on to whoever walks or clicks.
class MenuBar {
public:
    /// How long it stays open after the player last looked.
    static constexpr float kOpenSeconds = 8.0F;
    static constexpr float kSlideSeconds = 0.2F;
    /// No app learns where the eyes look, so the head counts when it points so near to the bar.
    static constexpr float kNearRadians = 0.262F;
    /// The same from below. Eyes look up at it then, and the head came down for it.
    static constexpr float kNearFromBelowRadians = 0.44F;

    struct Seen {
        /// The first button, then the pages, then others that always show. In the player's
        /// room, and empty while there is none.
        std::span<const ButtonGroup::Place> places;
        /// Something else round near them.
        const ButtonGroup::Place& beside;
        HeadPose head;
    };

    /// So many buttons come out of the first one, and `others` are always there.
    MenuBar(std::size_t pages, std::size_t others) : pages_(pages), buttons_(1 + pages + others) {}

    /// Call once a frame, before anyone else reads the pinches. Tells which button was
    /// pressed, if it was not the first.
    [[nodiscard]] std::optional<std::size_t> update(PinchClaims& pinches, const Seen& seen,
                                                    float seconds);

    /// Call after a press that the player has to see the result of.
    void stay_open() {
        is_open_ = true;
        seconds_left_ = kOpenSeconds;
    }

    void fold() { is_open_ = false; }

    [[nodiscard]] bool is_open() const { return is_open_; }
    /// How far the pages have come out, from 0 to 1.
    [[nodiscard]] float out() const;
    [[nodiscard]] float pressed(std::size_t number) const { return buttons_.pressed(number); }
    [[nodiscard]] std::optional<ButtonGroup::Missed> missed() const { return buttons_.missed(); }

private:
    /// How far a way that starts at the eyes is from the line through all buttons.
    [[nodiscard]] std::optional<float> radians_beside(const Ray& way) const;
    /// Whether a pinch began, and where.
    enum class Pinched { No, OnIt, Beside };
    [[nodiscard]] Pinched look_for_new(const PinchClaims& pinches);
    [[nodiscard]] bool looks_at_it(const HeadPose& head) const;

    std::size_t pages_;
    ButtonGroup buttons_;
    std::vector<ButtonGroup::Place> places_;
    bool is_open_ = false;
    float progress_ = 0.0F;
    float seconds_left_ = 0.0F;
    /// The highest pinch number seen, as they count up.
    std::uint32_t newest_ = 0;
};

}  // namespace vw::client
