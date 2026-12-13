#pragma once

#include <VWPhysics/Core/Turn.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

namespace vw::client {

/// How something stands in the axes of the planet that is not turned in a frame.
struct FrameTurn {
    [[nodiscard]] static physics::Turn of(const globe::LocalFrame& frame) {
        return physics::Turn::upright(physics::Real3::from(frame.up()), physics::Real3::from(frame.right()));
    }
    /// The same seen from another frame.
    [[nodiscard]] static physics::Turn between(const globe::LocalFrame& seen_from, const globe::LocalFrame& frame) {
        return (of(seen_from).back() * of(frame)).normalized();
    }
};

}  // namespace vw::client
