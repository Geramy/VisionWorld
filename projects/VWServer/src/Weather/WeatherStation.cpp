#include <VWServer/Weather/WeatherStation.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

/// Puts the paces that lie `share` of the way between two skies into `weather`.
void set_paces(CloudWeather& weather, const CloudWeather& from, const CloudWeather& to, float share) {
    weather.cover = std::lerp(from.cover, to.cover, share);
    weather.change_per_second = std::lerp(from.change_per_second, to.change_per_second, share);
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        weather.layers[i].wind_x = std::lerp(from.layers[i].wind_x, to.layers[i].wind_x, share);
        weather.layers[i].wind_z = std::lerp(from.layers[i].wind_z, to.layers[i].wind_z, share);
    }
}

}  // namespace

WeatherStation::WeatherStation(const CloudWeather& start, std::uint16_t tick_rate_hz)
    : tick_rate_hz_(tick_rate_hz), forecast_{{0, start}} {}

void WeatherStation::turn_to(const CloudWeather& wanted, std::uint32_t seconds) {
    turn_ = {forecast_.back().weather(), wanted, std::max(seconds, 1U), 0};
}

std::optional<packets::VWCloudWeatherPacket> WeatherStation::step(std::uint32_t tick) {
    while (forecast_.size() > 1 && forecast_[1].server_tick() <= tick) {
        forecast_.pop_front();
    }
    // One small change a second is too fine to see.
    if (!turn_ || tick < next_change_at_) {
        return std::nullopt;
    }
    next_change_at_ = tick + tick_rate_hz_;
    const auto when = tick + kNoticeSeconds * tick_rate_hz_;
    auto weather = at(when);
    ++turn_->steps_done;
    set_paces(weather, turn_->from, turn_->to,
              static_cast<float>(turn_->steps_done) / static_cast<float>(turn_->steps));
    if (turn_->steps_done == turn_->steps) {
        turn_.reset();
    }
    return forecast_.emplace_back(when, weather);
}

CloudWeather WeatherStation::at(std::uint32_t tick) const {
    auto holding = forecast_.begin();
    while (std::next(holding) != forecast_.end() && std::next(holding)->server_tick() <= tick) {
        ++holding;
    }
    auto weather = holding->weather();
    weather.advance(static_cast<double>(tick - holding->server_tick()) / tick_rate_hz_);
    return weather;
}

}  // namespace vw::server
