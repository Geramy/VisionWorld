#pragma once

#include <VWShared/Globe/Vector.hpp>

namespace vw::globe {

/// The planet. Everything that the server decides about it is worked out with sums,
/// products, quotients and square roots only, which are the same on every processor.
struct Ball {
    /// From the centre to the level of the sea.
    static constexpr double kRadiusMetres = 1'440'000.0;
    /// At the level of the sea, in metres per second squared.
    static constexpr double kGravity = 9.81;

    /// What pulls at something, `from_centre` metres from the centre in the axes of the
    /// planet: towards the centre, and weaker with the square of the distance. Not for the
    /// centre itself.
    [[nodiscard]] static Vector gravity_at(const Vector& from_centre) {
        const auto squared = from_centre.dot(from_centre);
        const auto pull = kGravity * kRadiusMetres * kRadiusMetres / (squared * std::sqrt(squared));
        return from_centre * -pull;
    }
};

}  // namespace vw::globe
