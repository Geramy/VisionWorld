#pragma once

#include <VWClientCore/Import/PreviewGrip.hpp>
#include <VWClientCore/Import/PreviewLink.hpp>
#include <VWClientCore/Import/PreviewMark.hpp>
#include <VWClientCore/Import/PreviewModel.hpp>
#include <VWClientCore/Import/PreviewPose.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Options/Sightline.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Where the player is and looks from, for the PreviewDesk.
struct PreviewScene {
    RoomPlacement room;
    HeadPose head;
    /// Where the point is that all places are measured from.
    wire::WorldPosition origin;
    /// Hands move on a screen and not in the room.
    bool is_on_glass = false;
};

/// For one frame.
struct PreviewMoment {
    const PreviewModel& model;
    const PreviewPose& pose;
    const LandBorders::Steps& mark;
};

/// Stands a file that may be imported in front of the player, for their eyes only, and lets
/// the hand that clicks move it.
class PreviewDesk {
public:
    /// `link` must outlive this.
    explicit PreviewDesk(PreviewLink& link) : link_(link) {}

    /// Call it once a frame, before anyone walks or asks for options with the same pinches.
    template <typename Ground>
    void update(PinchClaims& claims, const PreviewScene& scene, const Ground& ground) {
        // The mark is measured from there.
        has_changed_ = has_changed_ || length(offset_between(scene_.origin, scene.origin)) > 0.0F;
        scene_ = scene;
        hear();
        if (!model_) {
            return;
        }
        hold(claims);
        stand(ground);
        tell();
    }

    /// Empty when there is nothing to see yet.
    [[nodiscard]] std::optional<PreviewMoment> moment() const {
        return model_ && mark_ ? std::optional{PreviewMoment{*model_, *pose_, mark_}} : std::nullopt;
    }
    /// Whether a look in the player's room meets it.
    [[nodiscard]] bool is_at(const Ray& look) const;

private:
    struct Held {
        std::uint32_t pinch;
        PreviewGrip grip;
    };

    void hear();
    void take(const PreviewLink::Step& step);
    void come_here();
    void hold(PinchClaims& claims);
    void begin(PinchClaims& claims);
    void tell();

    [[nodiscard]] PreviewGrip::Reach reach_of(const Pinch& pinch, const wire::WorldPosition& from) const;

    template <typename Ground>
    void stand(const Ground& ground) {
        const auto place = offset_between(scene_.origin, pose_->place);
        const auto under = ground.at(place.x(), place.z());
        if (!under.is_known) {
            return;
        }
        const auto height = std::max(under.height, ground.water_at(place.x(), place.z()));
        const bool is_level = std::abs(height - place.y()) < kSameMetres;
        if (mark_ && is_level && !has_changed_) {
            return;
        }
        pose_->place = moved_by(pose_->place, {0.0F, height - place.y(), 0.0F});
        mark_ = PreviewMark::around(*pose_, model_->facts, ground, scene_.origin);
        has_changed_ = false;
    }

    static constexpr float kSameMetres = 0.005F;
    /// Eyes and fingers do not aim exactly.
    static constexpr float kAimMetres = 0.05F;

    PreviewLink& link_;
    PreviewScene scene_;
    std::optional<PreviewModel> model_;
    std::optional<PreviewPose> pose_;
    std::optional<Held> held_;
    /// One that began elsewhere takes nothing when it passes here.
    std::uint32_t last_pinch_ = 0;
    PreviewDrag way_ = PreviewDrag::Move;
    bool has_changed_ = false;
    LandBorders::Steps mark_;
    PreviewLink::Report told_;
};

}  // namespace vw::client
