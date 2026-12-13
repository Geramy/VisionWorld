#include <VWShared/Globe/LocalFrame.hpp>

namespace vw::globe {

LocalFrame LocalFrame::facing_north(const Place& origin) {
    const auto up = origin.up();
    const Vector east{up.z, 0.0, -up.x};
    // So near to a pole even a step sideways would turn the frame.
    constexpr auto kAtPole = 1.0e-9;
    return {origin, east.length() > kAtPole ? east.normalized() : Vector{1.0, 0.0, 0.0}, up};
}

LocalFrame LocalFrame::facing(const Place& origin, const Vector& ahead) {
    const auto up = origin.up();
    return {origin, ahead.cross(up).normalized(), up};
}

LocalFrame LocalFrame::carried_to(const Place& origin) const {
    const auto up = origin.up();
    const auto bend = up_.cross(up);
    const auto share = 1.0 + up_.dot(up);
    // On the other side of the planet no way is the straight one.
    if (share < 1.0e-6) {
        return facing_north(origin);
    }
    const auto across = bend.cross(right_);
    const auto right = right_ + across + bend.cross(across) * (1.0 / share);
    // Takes away what rounding has bent, or many small moves would add up.
    return {origin, (right - up * right.dot(up)).normalized(), up};
}

}  // namespace vw::globe
