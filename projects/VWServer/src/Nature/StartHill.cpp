#include <VWServer/Nature/StartHill.hpp>

#include <VWServer/Nature/ExactMath.hpp>

namespace vw::server {

double StartHill::height(double x, double z) const {
    constexpr auto kDrop = -9.0;
    const auto hills = 14.0 * (noise_.at(x * 0.012, z * 0.012, 0) - 0.5) +
                       5.0 * (noise_.at(x * 0.035, z * 0.035, 1) - 0.5);
    const auto coast = -32.0 * exact::step(30.0, 190.0, x);
    return (kDrop + hills + coast) * exact::step(5.0, 60.0, exact::length(x, z));
}

double StartHill::share(double x, double z) {
    return 1.0 - exact::step(kRadius, kEnd, exact::length(x, z));
}

}  // namespace vw::server
