#include <VWClientCore/Import/PreviewGrip.hpp>

#include <VWClientCore/Import/PreviewAdvice.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using avatar::Vector3;

/// Where the look through the hand reaches the height that the thing stands on.
Vector3 under(const PreviewGrip::Reach& reach) {
    const auto way = reach.hand - reach.eyes;
    const auto level = std::hypot(way.x, way.z);
    // At or above the horizon that is nowhere, so it goes as far as it may.
    const auto steps = way.y < -1e-4F ? -reach.eyes.y / way.y : PreviewGrip::kFurthestMetres;
    const auto most = PreviewGrip::kFurthestMetres / std::max(level, 1e-4F);
    return reach.eyes + way * std::clamp(steps, 0.0F, most);
}

}  // namespace

Vector3 PreviewGrip::way_over_ground(const Reach& now) const {
    if (now.is_on_glass) {
        return under(now) - under(first_);
    }
    const auto away = std::hypot(first_.eyes.x, first_.eyes.z);
    return (now.hand - first_.hand) * std::clamp(away / kArmMetres, 1.0F, 20.0F);
}

PreviewPose PreviewGrip::moved(const Reach& now, const PreviewFacts& facts, const Scene& scene) const {
    auto pose = pose_;
    const auto hand = now.hand - first_.hand;
    switch (way_) {
        case PreviewDrag::Move: {
            const auto way = way_over_ground(now);
            const auto from = scene.from(pose_.place);
            pose.place = scene.at({from.x() + way.x, from.y(), from.z() + way.z});
            break;
        }
        case PreviewDrag::Turn: {
            // Its near side goes with the hand.
            const auto away = std::max(std::hypot(first_.eyes.x, first_.eyes.z), 1e-4F);
            const auto to_the_right = (hand.x * first_.eyes.z - hand.z * first_.eyes.x) / away;
            pose.yaw = std::remainder(
                pose_.yaw + 2 * std::numbers::pi_v<float> * to_the_right / kMetresForATurn,
                2 * std::numbers::pi_v<float>);
            break;
        }
        case PreviewDrag::Size: {
            const auto longest = facts.longest_side();
            pose.scale = std::clamp(pose_.scale * std::exp2(hand.y / kMetresForDouble),
                                    PreviewAdvice::kShortestMetres / longest,
                                    PreviewAdvice::kLongestMetres / longest);
            break;
        }
    }
    return pose;
}

}  // namespace vw::client
