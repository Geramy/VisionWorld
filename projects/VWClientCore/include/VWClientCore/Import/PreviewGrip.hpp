#pragma once

#include <VWClientCore/Import/PreviewPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>

namespace vw::client {

/// What a hand changes about a preview that it holds.
enum class PreviewDrag : std::uint8_t { Move, Turn, Size };

/// A preview in a hand that pinches. All places are in metres from where it stood when the
/// pinch began, in the axes of the scene.
class PreviewGrip {
public:
    struct Reach {
        avatar::Vector3 eyes;
        avatar::Vector3 hand;
        /// The hand moves on a screen and not in the room.
        bool is_on_glass = false;
    };

    /// Half a metre of the hand, to the side, turns it once around.
    static constexpr float kMetresForATurn = 0.5F;
    /// So far up, the hand makes it twice as large, and as far down half as large.
    static constexpr float kMetresForDouble = 0.15F;
    /// What is further away than this moves further than the hand.
    static constexpr float kArmMetres = 0.6F;
    static constexpr float kFurthestMetres = 60.0F;

    PreviewGrip(PreviewDrag way, const PreviewPose& pose, const Reach& first)
        : way_(way), pose_(pose), first_(first) {}

    /// How it stands after the hand went there. It keeps the height of the place.
    [[nodiscard]] PreviewPose moved(const Reach& now, const PreviewFacts& facts, const Scene& scene) const;

    /// Where it stood when the pinch began.
    [[nodiscard]] const wire::WorldPosition& from() const { return pose_.place; }

private:
    [[nodiscard]] avatar::Vector3 way_over_ground(const Reach& now) const;

    PreviewDrag way_;
    PreviewPose pose_;
    Reach first_;
};

}  // namespace vw::client
