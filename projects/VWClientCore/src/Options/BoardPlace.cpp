#include <VWClientCore/Options/BoardPlace.hpp>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

using Side = OptionBoard::Side;

/// 1 for a board that is all free, and less the more it is covered or outside the view.
float freedom(const OptionBoard& board, const HeadPose& head, const PlateCover& hung) {
    constexpr float kEasyToRead = 25.0F * std::numbers::pi_v<float> / 180.0F;
    const auto& panel = board.panel();
    const wire::Vec3 eye{head.x, head.y, head.z};
    const auto yaw = std::atan2(eye.x() - panel.centre.x(), eye.z() - panel.centre.z());
    const auto aside =
        std::abs(std::remainder(yaw - head.yaw, 2.0F * std::numbers::pi_v<float>));
    const auto uncovered = hung.left_of({panel.centre, panel.right, panel.up}, eye);
    return uncovered - std::max(aside - kEasyToRead, 0.0F);
}

}  // namespace

OptionBoard BoardPlace::hang(const Thing& thing, const OptionLook& shown, const HeadPose& head,
                             const PlateCover& hung, const BoardFit& fit) {
    /// So much freer must the other side be.
    constexpr float kWorthChanging = 0.2F;
    const auto on = [&](Side side) {
        return OptionBoard{thing.look, thing.metres_away, thing.half_width, side, shown, fit};
    };
    const auto other = side_ == Side::Right ? Side::Left : Side::Right;
    const auto here = on(side_);
    const auto there = on(other);
    if (freedom(there, head, hung) > freedom(here, head, hung) + kWorthChanging) {
        side_ = other;
        return there;
    }
    return here;
}

}  // namespace vw::client
