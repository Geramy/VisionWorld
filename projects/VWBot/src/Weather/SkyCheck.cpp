#include <VWBot/Weather/SkyCheck.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::bot {

double SkyCheck::metres_apart(const std::optional<CloudWeather>& a,
                              const std::optional<CloudWeather>& b) {
    if (!a || !b || a->seed != b->seed) {
        return std::numeric_limits<double>::infinity();
    }
    auto furthest = 0.0;
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        // The short way round, because drift starts again at its period.
        const auto x = std::remainder(a->layers[i].drift_x - b->layers[i].drift_x,
                                      CloudWeather::kDriftPeriodMetres);
        const auto z = std::remainder(a->layers[i].drift_z - b->layers[i].drift_z,
                                      CloudWeather::kDriftPeriodMetres);
        furthest = std::max(furthest, std::hypot(x, z));
    }
    return furthest;
}

}  // namespace vw::bot
