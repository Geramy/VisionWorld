#pragma once

#include <VWClientCore/Timing/RecentMinimum.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/PersonMotion.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace vw::client {

/// Turns the server's few pictures a second into smooth movement of everybody around.
/// News of a person may be late, lost, double or out of order; see PersonMotion.
class AvatarMotion {
public:
    void add(const AvatarSnapshot& snapshot);

    /// Moves everyone on by the time since the last frame.
    void advance(float seconds);

    [[nodiscard]] std::span<const AvatarPose> poses() const { return poses_; }

private:
    struct Person {
        PersonMotion motion;
        std::string name;
        std::shared_ptr<const avatar::AvatarLook> look;
        bool is_blocked = false;
        std::optional<AvatarPose> last_pose;
    };

    void start_again(const AvatarSnapshot& snapshot);
    void meet(const AvatarSnapshot& snapshot);
    void hear(const Sighting& sighting);
    /// Turns them gradually, and has their legs follow how far they come.
    static void walk(AvatarPose& pose, const AvatarPose& last, float seconds);

    /// Seconds of the server's time, from the first tick that this visit heard of.
    [[nodiscard]] double seconds_at(std::uint32_t tick) const;
    [[nodiscard]] double server_now() const { return now_ - lag_.value(); }

    std::optional<std::uint32_t> visit_;
    std::uint32_t first_tick_ = 0;
    std::uint16_t tick_rate_hz_ = 1;
    wire::WorldPosition origin_{};
    /// Seconds that were shown since the visit began, and how far the server's fastest
    /// news lies behind them.
    double now_ = 0.0;
    RecentMinimum lag_;
    std::map<PlayerId, Person> people_;
    std::vector<AvatarPose> poses_;
};

}  // namespace vw::client
