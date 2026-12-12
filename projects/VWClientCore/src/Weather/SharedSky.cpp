#include <VWClientCore/Weather/SharedSky.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr auto kMetres = CloudWeather::kDriftPeriodMetres;
constexpr auto kChange = CloudWeather::kChangePeriod;

double wrapped(double value, double period) {
    return value - period * std::floor(value / period);
}

/// The short way round from one value to another.
double gap(double from, double to, double period) {
    return std::remainder(to - from, period);
}

double moved_towards(double from, double to, double limit, double period) {
    return wrapped(from + std::clamp(gap(from, to, period), -limit, limit), period);
}

}  // namespace

void SharedSky::advance(double seconds) {
    told_.advance(seconds);
    shown_.advance(seconds);

    const auto melted = seconds / kMeltSeconds;
    if (is_far_off()) {
        strength_ = std::max(strength_ - melted, 0.0);
        if (strength_ == 0.0) {
            shown_ = told_;
        }
        return;
    }
    strength_ = std::min(strength_ + melted, 1.0);
    catch_up(seconds);
}

double SharedSky::pattern_x(std::size_t layer, const wire::WorldPosition& origin) const {
    return wrapped(static_cast<double>(origin.sector_x()) * kSectorSizeMetres +
                       origin.local().x() - shown_.layers[layer].drift_x, kMetres);
}

double SharedSky::pattern_z(std::size_t layer, const wire::WorldPosition& origin) const {
    return wrapped(static_cast<double>(origin.sector_z()) * kSectorSizeMetres +
                       origin.local().z() - shown_.layers[layer].drift_z, kMetres);
}

bool SharedSky::is_far_off() const {
    auto metres = 0.0;
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        const auto& told = told_.layers[i];
        const auto& shown = shown_.layers[i];
        metres = std::max({metres, std::abs(gap(shown.drift_x, told.drift_x, kMetres)),
                           std::abs(gap(shown.drift_z, told.drift_z, kMetres))});
    }
    return shown_.seed != told_.seed || metres > kFarMetres ||
           std::abs(gap(shown_.change, told_.change, kChange)) > kFarChange;
}

void SharedSky::catch_up(double seconds) {
    const auto metres = kCatchUpMetresPerSecond * seconds;
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        const auto& told = told_.layers[i];
        auto& shown = shown_.layers[i];
        shown.drift_x = moved_towards(shown.drift_x, told.drift_x, metres, kMetres);
        shown.drift_z = moved_towards(shown.drift_z, told.drift_z, metres, kMetres);
        shown.wind_x = told.wind_x;
        shown.wind_z = told.wind_z;
    }
    shown_.change =
        moved_towards(shown_.change, told_.change, kCatchUpChangePerSecond * seconds, kChange);
    shown_.change_per_second = told_.change_per_second;

    constexpr auto kCoverPerSecond = 0.02F;
    const auto cover = kCoverPerSecond * static_cast<float>(seconds);
    shown_.cover += std::clamp(told_.cover - shown_.cover, -cover, cover);
}

}  // namespace vw::client
