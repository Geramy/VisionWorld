#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Keeps a look on a person who walks on, without every sway of their steps.
class FollowedPerson {
public:
    static constexpr float kHalfWidthMetres = 0.35F;

    /// Starts with the look that found them.
    FollowedPerson(PlayerId player, const Ray& look, float metres_away);

    /// False once they have left the world or the view.
    [[nodiscard]] bool update(std::span<const AvatarPose> people, const RoomPlacement& room,
                              const HeadPose& head, float seconds);

    /// From the eyes to their chest.
    [[nodiscard]] const Ray& look() const { return look_; }
    [[nodiscard]] float metres_away() const { return metres_away_; }
    [[nodiscard]] float half_width() const { return half_width_; }

private:
    PlayerId player_;
    Ray look_;
    float metres_away_;
    float half_width_ = kHalfWidthMetres;
};

}  // namespace vw::client
