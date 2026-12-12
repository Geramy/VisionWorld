#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Weather/CloudWeather.hpp>

#include <cstdint>

namespace vw::packets {

/// The sky as it is at one tick, which may lie a little ahead. It goes on by
/// itself from there until the next one holds. Sent on joining and on every change.
/// A change comes early enough for everyone to make it at the same moment.
class VWCloudWeatherPacket : public IVWTcpPacket<VWCloudWeatherPacket> {
public:
    static constexpr PacketId kId = PacketId::CloudWeather;

    VWCloudWeatherPacket(std::uint32_t server_tick, const CloudWeather& weather)
        : server_tick_(server_tick), weather_(weather) {}

    [[nodiscard]] std::uint32_t server_tick() const { return server_tick_; }
    [[nodiscard]] const CloudWeather& weather() const { return weather_; }

private:
    friend class IVWPacket<VWCloudWeatherPacket>;

    [[nodiscard]] static std::optional<VWCloudWeatherPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::uint32_t server_tick_;
    CloudWeather weather_;
};

}  // namespace vw::packets
