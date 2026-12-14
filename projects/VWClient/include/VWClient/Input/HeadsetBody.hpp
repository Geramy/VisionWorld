#pragma once

#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Input/IBody.hpp>
#include <VWClient/Input/PlayerControls.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

namespace vw::client {

/// The player's own head, hands and game controller.
class HeadsetBody : public IBody<HeadsetBody> {
public:
    static constexpr auto kButtons = SideButtons::Form::Bar;
    static constexpr bool kDragsOnGlass = false;

    /// `hands` must outlive this.
    explicit HeadsetBody(HandReader& hands) : controls_(hands, head_) {}

    [[nodiscard]] HeadTracker& head() { return head_; }
    [[nodiscard]] PlayerControls& controls() { return controls_; }

private:
    friend IBody<HeadsetBody>;

    [[nodiscard]] const std::optional<PlayerStance>& do_stance() const { return head_.stance(); }
    [[nodiscard]] const std::optional<float>& do_neck_height() const {
        return head_.neck_height();
    }
    [[nodiscard]] WalkInput do_read(const PlayerStance& stance, const PlayerControls::Aim& aim,
                                    float seconds) {
        return controls_.read(stance, aim, seconds, !is_menu_open_);
    }
    [[nodiscard]] std::optional<std::uint32_t> do_walking_pinch() const {
        return controls_.walking_pinch();
    }
    [[nodiscard]] LandBorders::Steps do_goal_mark(const WorldGround& ground) {
        return controls_.goal_mark(ground);
    }
    void do_notice_speed(float metres_per_second, float seconds) {
        controls_.notice_speed(metres_per_second, seconds);
    }
    void do_notice_move() { controls_.stop_walking_on(); }
    void do_carry(const SceneMove& move) { controls_.carry(move); }
    /// A page hangs beside the world and takes the pinches on it, so walking goes on.
    void do_set_paused(bool is_menu_open) { is_menu_open_ = is_menu_open; }

    HeadTracker head_;
    PlayerControls controls_;
    bool is_menu_open_ = false;
};

}  // namespace vw::client
