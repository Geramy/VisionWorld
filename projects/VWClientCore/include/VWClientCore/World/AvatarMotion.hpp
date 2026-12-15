#pragma once

#include <VWClientCore/Timing/RecentMinimum.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/AvatarSnapshot.hpp>
#include <VWClientCore/World/ForwardWalk.hpp>
#include <VWClientCore/World/PersonMotion.hpp>
#include <VWClientCore/World/PoseStream.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {

/// Turns the server's few pictures a second into smooth movement of everybody around.
/// News of a person may be late, lost, double or out of order; see PersonMotion.
class AvatarMotion {
public:
    /// People are shown in `scene`.
    void add(const AvatarSnapshot& snapshot, const Scene& scene);
    /// The same where there may be nothing new.
    void add(const std::optional<AvatarSnapshot>& news, const Scene& scene) {
        if (news) {
            add(*news, scene);
        }
    }

    /// Everybody stays where they are in a scene that begins somewhere else.
    void carry(const SceneMove& move);

    /// Moves everyone on by the time since the last frame.
    void advance(float seconds);

    /// How often since the last call somebody was shown going more than a millimetre against
    /// their way, from one frame to the next.
    [[nodiscard]] std::uint32_t take_steps_back() { return std::exchange(steps_back_, 0); }

    [[nodiscard]] std::span<const AvatarPose> poses() const { return poses_; }

private:
    struct Person {
        PersonMotion motion;
        ForwardWalk walk{};
        std::string name;
        std::shared_ptr<const avatar::AvatarLook> look;
        bool is_blocked = false;
        CompanionRole companion = CompanionRole::None;
        std::optional<AvatarPose> last_pose;
        PoseStream held{};
        /// The last of it, and how much of it counts, from 0 to 1.
        avatar::TrackedBody body{};
        float body_share = 0.0F;
        /// Which way the head faces, as the server tells it.
        float yaw = 0.0F;
    };

    void start_again(const AvatarSnapshot& snapshot, const Scene& scene);
    void meet(const AvatarSnapshot& snapshot);
    void hear(const Sighting& sighting);
    void hear(const HeldPose& pose);
    /// Takes the body from below the head to where it really is.
    static void hold(AvatarPose& pose, Person& person, float seconds);
    /// Has their legs follow how far they come.
    static void walk(AvatarPose& pose, const AvatarPose& last, float seconds);

    /// Seconds of the server's time, from the first tick that this visit heard of.
    [[nodiscard]] double seconds_at(std::uint32_t tick) const;
    [[nodiscard]] double server_now() const { return now_ - lag_.value(); }

    std::optional<std::uint32_t> visit_;
    std::uint32_t first_tick_ = 0;
    std::uint16_t tick_rate_hz_ = 1;
    Scene scene_;
    /// Seconds that were shown since the visit began, and how far the server's fastest
    /// news lies behind them.
    double now_ = 0.0;
    RecentMinimum lag_;
    std::map<PlayerId, Person> people_;
    std::vector<AvatarPose> poses_;
    std::uint32_t steps_back_ = 0;
};

}  // namespace vw::client
