#pragma once

#include <VWClientCore/Body/Blinking.hpp>
#include <VWClientCore/Body/BodyPlace.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/Footwork.hpp>
#include <VWClientCore/Body/Gaze.hpp>
#include <VWClientCore/Body/LegReach.hpp>
#include <VWClientCore/Body/Trunk.hpp>
#include <VWClientCore/Body/UpperBody.hpp>
#include <VWShared/Avatar/BodyPose.hpp>

#include <array>
#include <optional>

namespace vw::client {

/// Makes up how one person moves from nothing but where they are in each frame. Every
/// part of the pose is only estimated, until somebody's headset says how they hold their
/// head and hands. A recording can replace parts too: see avatar::IPoseSource.
class BodyMotion {
public:
    BodyMotion(const BodyShape& shape, std::uint64_t person);

    /// Goes on as before, in a body that is built in another way.
    void take_shape(const BodyShape& shape);

    /// They walk on as they did in a scene that begins somewhere else.
    void carry(const SceneMove& move) {
        footwork_.carry(move);
        if (last_feet_) {
            last_feet_ = move(*last_feet_);
        }
    }

    struct Moment {
        BodyPlace place;
        /// How far the ground is below the feet, in a jump or in water.
        float metres_up = 0.0F;
        /// The eyes of someone near, in the world.
        std::optional<avatar::Vector3> somebody;
        float seconds = 0.0F;
        /// Null for someone of whom only the place is known.
        const avatar::TrackedBody* tracked = nullptr;
        /// Otherwise they look around.
        bool looks_ahead = false;
    };

    template <typename Ground>
    void advance(const Moment& moment, const IGround<Ground>& ground) {
        move(moment);
        const auto& feet = footwork_.feet();
        bend_legs(moment, feet,
                  {ground.at(feet[0].print.place.x, feet[0].print.place.z),
                   ground.at(feet[1].print.place.x, feet[1].print.place.z)});
    }

    [[nodiscard]] const avatar::BodyPose& pose() const { return pose_; }
    /// Where the feet are in the world, and whether they stand there.
    [[nodiscard]] const Footwork::Feet& feet() const { return footwork_.feet(); }

private:
    void move(const Moment& moment);
    void bend_legs(const Moment& moment, const Footwork::Feet& feet,
                   const std::array<GroundPoint, 2>& ground);
    [[nodiscard]] LegReach::Goal hanging(std::size_t leg) const;
    void write_leg(std::size_t leg, const avatar::Vector3& hips, const LegReach::Goal& goal, float turn);

    BodyShape shape_;
    std::array<LegReach, 2> legs_;
    Footwork footwork_;
    Trunk trunk_;
    Gaze gaze_;
    Blinking blinking_;
    UpperBody upper_;
    /// Where the hips should be, before the legs have their say.
    Posture::Hips hips_;
    Gait gait_ = Gait::at(0.0F);
    avatar::BodyPose pose_;

    std::optional<avatar::Vector3> last_feet_;
    avatar::Vector3 velocity_;
    float speed_ = 0.0F;
    float pace_ = 0.0F;
    /// See Gait::at().
    float ahead_ = 1.0F;
    /// From 0, on the ground, to 1.
    float in_air_ = 0.0F;
    float hips_up_ = 0.0F;
};

}  // namespace vw::client
