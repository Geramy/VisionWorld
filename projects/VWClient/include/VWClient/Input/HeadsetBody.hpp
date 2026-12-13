#pragma once

#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Input/IBody.hpp>
#include <VWClient/Input/PlayerControls.hpp>

namespace vw::client {

/// The player's own head, hands and game controller.
class HeadsetBody : public IBody<HeadsetBody> {
public:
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
    [[nodiscard]] WalkInput do_read(const PlayerStance& stance, float seconds) {
        return controls_.read(stance, seconds);
    }
    [[nodiscard]] const std::optional<Pinch>& do_hand() const { return controls_.hand(); }
    [[nodiscard]] bool do_is_walking() const { return controls_.is_walking(); }
    void do_notice_speed(float metres_per_second, float seconds) {
        controls_.notice_speed(metres_per_second, seconds);
    }
    void do_notice_move() { controls_.stop_walking_on(); }
    void do_set_paused(bool is_paused) { controls_.set_paused(is_paused); }

    HeadTracker head_;
    PlayerControls controls_;
};

}  // namespace vw::client
