#pragma once

#include <VWClientCore/Movement/WalkAim.hpp>
#include <VWClientCore/Movement/WalkInput.hpp>
#include <VWClientCore/Ownership/LandBorders.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/SceneMove.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// The player as a device knows them: where their head is in their room, and how they ask
/// to move. `kDragsOnGlass` says whether hands move on a screen and not in the room.
template <typename Derived>
class IBody {
public:
    /// Empty before the device has found out.
    [[nodiscard]] const std::optional<PlayerStance>& stance() const { return self().do_stance(); }
    /// How high the neck is over the floor of the room. Empty before that too.
    [[nodiscard]] const std::optional<float>& neck_height() const {
        return self().do_neck_height();
    }

    /// Once a frame. `stance` is in the player's room, and `aim` finds what they look at.
    template <typename Ground>
    [[nodiscard]] WalkInput read(const PlayerStance& stance, const WalkAim<Ground>& aim,
                                 float seconds) {
        return self().do_read(stance, aim, seconds);
    }
    /// The number of the pinch that walked in the last read(), which opens nothing.
    [[nodiscard]] std::optional<std::uint32_t> walking_pinch() const {
        return self().do_walking_pinch();
    }
    /// Marks where they walk to. Null when there is nothing to mark.
    template <typename Ground>
    [[nodiscard]] LandBorders::Steps goal_mark(const Ground& ground) {
        return self().do_goal_mark(ground);
    }

    /// After each step, as something may have blocked the way.
    void notice_speed(float metres_per_second, float seconds) {
        self().do_notice_speed(metres_per_second, seconds);
    }
    /// The player stands somewhere else now, without having walked there.
    void notice_move() { self().do_notice_move(); }

    /// What they walk to stays where it is in a scene that begins somewhere else.
    void carry(const SceneMove& move) { self().do_carry(move); }

    /// While a page of the menu is open. Where it covers the world, the player does not move.
    void set_paused(bool is_paused) { self().do_set_paused(is_paused); }

private:
    friend Derived;
    IBody() = default;

    [[nodiscard]] Derived& self() { return static_cast<Derived&>(*this); }
    [[nodiscard]] const Derived& self() const { return static_cast<const Derived&>(*this); }
};

}  // namespace vw::client
