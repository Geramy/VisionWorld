#include <VWShared/Land/CityPlace.hpp>

#include <cmath>

namespace vw::land {

CityPlace::Heading CityPlace::Heading::at(const globe::Vector& direction) {
    const auto steps = [size = direction.length()](double along) {
        return static_cast<std::int32_t>(std::floor(along / size * kSteps + 0.5));
    };
    return {steps(direction.x), steps(direction.y), steps(direction.z)};
}

CityPlace CityPlace::facing_north(const wire::WorldPosition& position) {
    return in(globe::LocalFrame::facing_north(place_of(position)));
}

CityPlace CityPlace::in(const globe::LocalFrame& frame) {
    return {.middle = globe::Place::above(frame.up(), 0.0), .ahead = Heading::at(frame.back() * -1.0)};
}

bool CityPlace::is_valid() const {
    constexpr auto kMostHeight = 1.0;
    if (!middle.is_valid() || !(std::abs(middle.height()) < kMostHeight)) {
        return false;
    }
    // Level, and neither too short nor too long to be read exactly.
    const auto direction = ahead.direction();
    const auto length = direction.length() / Heading::kSteps;
    return length > 0.9 && length < 1.1 && std::abs(direction.dot(middle.up())) < 1.0e-3 * Heading::kSteps;
}

}  // namespace vw::land
