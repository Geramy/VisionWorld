#pragma once

#include <VWClientCore/World/SceneMove.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {

/// Draws nobody back against the way they go. Somebody who was guessed too far ahead stands
/// or walks more slowly until they are right again.
class ForwardWalk {
public:
    using Vector3 = avatar::Vector3;

    /// Where to show them in this frame. `wanted` is the right place, and `speed` is how they
    /// really move there, in metres a second.
    [[nodiscard]] Vector3 next(const Vector3& wanted, const Vector3& speed, float seconds);

    /// The same in a scene that begins somewhere else.
    void carry(const SceneMove& move);

    /// How often since the last call they went more than a millimetre back all the same, as the
    /// server put them elsewhere.
    [[nodiscard]] std::uint32_t take_steps_back() { return std::exchange(steps_back_, 0); }

private:
    std::optional<Vector3> shown_;
    /// From the right place to the one that is shown.
    Vector3 ahead_{};
    /// The directions they really went and were shown going last, of length 1.
    Vector3 way_{};
    Vector3 shown_way_{};
    std::uint32_t steps_back_ = 0;
};

}  // namespace vw::client
