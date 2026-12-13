#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <optional>

namespace vw::client {

/// The player as a device knows them: where their head is in their room, and how they ask
/// to move.
template <typename Derived>
class IBody {
public:
    /// Empty before the device has found out.
    [[nodiscard]] const std::optional<PlayerStance>& stance() const { return self().do_stance(); }
    /// How high the neck is over the floor of the room. Empty before that too.
    [[nodiscard]] const std::optional<float>& neck_height() const {
        return self().do_neck_height();
    }

    /// Once a frame. `stance` is in the player's room.
    [[nodiscard]] WalkInput read(const PlayerStance& stance, float seconds) {
        return self().do_read(stance, seconds);
    }
    /// The pinch of the last read() that could hold something, and whether it walked.
    [[nodiscard]] const std::optional<Pinch>& hand() const { return self().do_hand(); }
    [[nodiscard]] bool is_walking() const { return self().do_is_walking(); }

    /// After each step, as something may have blocked the way.
    void notice_speed(float metres_per_second, float seconds) {
        self().do_notice_speed(metres_per_second, seconds);
    }
    /// The player stands somewhere else now, without having walked there.
    void notice_move() { self().do_notice_move(); }

    /// While paused the player does not move.
    void set_paused(bool is_paused) { self().do_set_paused(is_paused); }

private:
    friend Derived;
    IBody() = default;

    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::client
