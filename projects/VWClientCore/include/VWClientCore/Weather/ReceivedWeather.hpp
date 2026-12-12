#pragma once

#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>

namespace vw::client {

/// What the server said about the sky, now and a little ahead.
class ReceivedWeather {
public:
    void take(const packets::VWCloudWeatherPacket& packet);

    /// The sky at a moment of the server's time. Empty before any was received.
    [[nodiscard]] std::optional<CloudWeather> at(double server_tick, std::uint16_t tick_rate_hz) const;

private:
    /// The server announces changes less far ahead than this many of them.
    static constexpr std::size_t kMaxKept = 16;

    std::map<std::uint32_t, CloudWeather> skies_;
};

}  // namespace vw::client
