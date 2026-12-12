#include <VWShared/Weather/CloudWeather.hpp>

#include <algorithm>
#include <cmath>

namespace vw {
namespace {

double wrapped(double value, double period) {
    const auto rest = std::fmod(value, period);
    return rest < 0.0 ? rest + period : rest;
}

/// False for NaN too, which compares with nothing.
template <typename Number>
bool is_between(Number value, Number lowest, Number highest) {
    return value >= lowest && value <= highest;
}

}  // namespace

CloudWeather CloudWeather::standard_at(double unix_seconds) {
    CloudWeather weather;
    weather.layers[0].wind_x = 11.0F;
    weather.layers[0].wind_z = 5.0F;
    weather.layers[1].wind_x = 24.0F;
    weather.layers[1].wind_z = -6.0F;
    weather.change_per_second = 1.0F / 256.0F;
    weather.advance(unix_seconds);
    return weather;
}

void CloudWeather::advance(double seconds) {
    for (auto& layer : layers) {
        layer.drift_x = wrapped(layer.drift_x + layer.wind_x * seconds, kDriftPeriodMetres);
        layer.drift_z = wrapped(layer.drift_z + layer.wind_z * seconds, kDriftPeriodMetres);
    }
    change = wrapped(change + change_per_second * seconds, kChangePeriod);
}

bool CloudWeather::is_valid() const {
    const auto is_layer_valid = [](const CloudLayer& layer) {
        return is_between(layer.drift_x, 0.0, kDriftPeriodMetres) &&
               is_between(layer.drift_z, 0.0, kDriftPeriodMetres) &&
               is_between(std::abs(layer.wind_x), 0.0F, kMaxWindMetresPerSecond) &&
               is_between(std::abs(layer.wind_z), 0.0F, kMaxWindMetresPerSecond);
    };
    return is_between(cover, 0.0F, 1.0F) && is_between(change, 0.0, kChangePeriod) &&
           is_between(change_per_second, 0.0F, kMaxChangePerSecond) &&
           std::ranges::all_of(layers, is_layer_valid);
}

}  // namespace vw
