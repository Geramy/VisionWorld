#pragma once

#include <VWServer/World/SessionTable.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

#include <cstdint>
#include <deque>
#include <optional>

namespace vw::server {

/// Owns the sky of one world. A change is announced before it holds, so that
/// everyone makes it at the same moment.
class WeatherStation {
public:
    /// How far ahead changes are announced. A connection slower than this sees the
    /// clouds shift a little.
    static constexpr std::uint32_t kNoticeSeconds = 2;

    WeatherStation(const CloudWeather& start, std::uint16_t tick_rate_hz);

    /// Turns the wind, the cover and the pace of change to those of `wanted`, little
    /// by little over `seconds`. Where the clouds are and their seed stay.
    void turn_to(const CloudWeather& wanted, std::uint32_t seconds);

    /// Returns what everyone must be told at this tick, if anything.
    [[nodiscard]] std::optional<packets::VWCloudWeatherPacket> step(std::uint32_t tick);

    /// Tells everyone what `step` returns.
    template <typename Transport>
    void tell(net::ITransport<Transport>& transport, const SessionTable& sessions,
              std::uint32_t tick) {
        if (const auto change = step(tick)) {
            for (const auto& [peer, unused] : sessions) {
                transport.send(peer, *change);
            }
        }
    }

    /// The same for someone who joins.
    template <typename Transport>
    void greet(net::ITransport<Transport>& transport, PeerId peer) const {
        for (const auto& sky : forecast_) {
            transport.send(peer, sky);
        }
    }

    /// What holds now and the changes already announced, for those who join.
    [[nodiscard]] const std::deque<packets::VWCloudWeatherPacket>& forecast() const {
        return forecast_;
    }

    [[nodiscard]] CloudWeather at(std::uint32_t tick) const;

private:
    struct Turn {
        CloudWeather from;
        CloudWeather to;
        std::uint32_t steps;
        std::uint32_t steps_done;
    };

    std::uint16_t tick_rate_hz_;
    std::uint32_t next_change_at_ = 0;
    std::deque<packets::VWCloudWeatherPacket> forecast_;
    std::optional<Turn> turn_;
};

}  // namespace vw::server
