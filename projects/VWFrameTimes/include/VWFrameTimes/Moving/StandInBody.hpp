#pragma once

#include <VWClient/Input/IBody.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <optional>

namespace vw::frame_times {

/// A player with the buttons of a headset who stands, or walks in a wide circle.
class StandInBody : public client::IBody<StandInBody> {
public:
    static constexpr auto kButtons = client::SideButtons::Form::Bar;
    static constexpr bool kDragsOnGlass = false;

    void set_walking(bool is_walking) { is_walking_ = is_walking; }

private:
    friend client::IBody<StandInBody>;

    [[nodiscard]] const std::optional<client::PlayerStance>& do_stance() const { return stance_; }
    [[nodiscard]] const std::optional<float>& do_neck_height() const { return neck_height_; }
    template <typename Aim>
    [[nodiscard]] client::WalkInput do_read(const client::PlayerStance&, const Aim&, float seconds) {
        constexpr float kTurnPerSecond = 0.1F;
        if (is_walking_) {
            stance_->yaw += kTurnPerSecond * seconds;
        }
        return {.forward = is_walking_ ? 1.0F : 0.0F};
    }
    [[nodiscard]] std::optional<std::uint32_t> do_walking_pinch() const { return std::nullopt; }
    template <typename Ground>
    [[nodiscard]] client::LandBorders::Steps do_goal_mark(const Ground&) {
        return nullptr;
    }
    void do_notice_speed(float, float) {}
    void do_notice_move() {}
    void do_carry(const client::SceneMove&) {}
    void do_set_paused(bool) {}

    bool is_walking_ = false;
    std::optional<client::PlayerStance> stance_{client::PlayerStance{}};
    std::optional<float> neck_height_{1.5F};
};

}  // namespace vw::frame_times
