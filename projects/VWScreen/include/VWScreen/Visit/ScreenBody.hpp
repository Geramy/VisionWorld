#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Input/IBody.hpp>
#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Touch/TouchDesk.hpp>
#include <VWClientCore/Touch/WalkKeys.hpp>
#include <VWScreen/Input/ScreenEvents.hpp>
#include <VWScreen/Input/ScreenThings.hpp>

#include <optional>
#include <vector>

namespace vw::client {

/// A player in front of a screen, who looks through it like through a window. Their room has
/// them always in the middle.
class ScreenBody : public IBody<ScreenBody> {
public:
    /// `hands` must outlive this.
    explicit ScreenBody(HandReader& hands);

    /// Takes in what happened since the last frame. Call it before anyone reads the pinches.
    void hear(std::vector<ScreenEvent> events, const ScreenThings& things, double now,
              float seconds);

    [[nodiscard]] const ScreenEye& eye() const { return eye_; }
    [[nodiscard]] const ThumbStick& stick() const { return desk_.stick(); }

private:
    friend IBody<ScreenBody>;

    [[nodiscard]] const std::optional<PlayerStance>& do_stance() const { return stance_; }
    [[nodiscard]] const std::optional<float>& do_neck_height() const { return neck_height_; }
    [[nodiscard]] WalkInput do_read(const PlayerStance& stance, float seconds);
    [[nodiscard]] const std::optional<Pinch>& do_hand() const { return hand_; }
    [[nodiscard]] bool do_is_walking() const { return is_walking_; }
    /// Keys, sticks and fingers only walk while they are held.
    void do_notice_speed(float, float) {}
    void do_notice_move() {}
    void do_set_paused(bool is_paused);

    void hear(const ScreenEvent& event, const ScreenThings& things);
    void read_sticks(float seconds);

    HandReader& hands_;
    ScreenEye eye_;
    TouchDesk desk_{eye_};
    WalkKeys keys_;
    StickControls controller_;
    /// From a game controller.
    WalkInput steered_;
    bool was_jumping_ = false;
    bool jumps_ = false;
    bool is_paused_ = false;
    bool is_walking_ = false;
    std::optional<Pinch> hand_;
    std::optional<PlayerStance> stance_{PlayerStance{}};
    std::optional<float> neck_height_;
};

}  // namespace vw::client
