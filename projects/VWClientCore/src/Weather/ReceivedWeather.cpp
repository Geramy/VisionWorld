#include <VWClientCore/Weather/ReceivedWeather.hpp>

#include <iterator>

namespace vw::client {

void ReceivedWeather::take(const packets::VWCloudWeatherPacket& packet) {
    skies_.insert_or_assign(packet.server_tick(), packet.weather());
    if (skies_.size() > kMaxKept) {
        skies_.erase(skies_.begin());
    }
}

std::optional<CloudWeather> ReceivedWeather::at(double server_tick,
                                                std::uint16_t tick_rate_hz) const {
    if (skies_.empty() || tick_rate_hz == 0) {
        return std::nullopt;
    }
    auto holding = skies_.begin();
    while (std::next(holding) != skies_.end() &&
           static_cast<double>(std::next(holding)->first) <= server_tick) {
        ++holding;
    }
    auto weather = holding->second;
    weather.advance((server_tick - static_cast<double>(holding->first)) / tick_rate_hz);
    return weather;
}

}  // namespace vw::client
