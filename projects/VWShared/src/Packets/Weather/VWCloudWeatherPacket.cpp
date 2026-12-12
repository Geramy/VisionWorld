#include <VWShared/Packets/Weather/VWCloudWeatherPacket.hpp>

#include <VWSchemas/weather/CloudWeather_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {
namespace {

static_assert(CloudWeather::kLayers == 2, "the schema has a low and a high layer");

wire::CloudLayer to_wire(const CloudLayer& layer) {
    return {layer.drift_x, layer.drift_z, layer.wind_x, layer.wind_z};
}

CloudLayer from_wire(const wire::CloudLayer& layer) {
    return {.drift_x = layer.drift_x(),
            .drift_z = layer.drift_z(),
            .wind_x = layer.wind_x(),
            .wind_z = layer.wind_z()};
}

}  // namespace

std::optional<VWCloudWeatherPacket> VWCloudWeatherPacket::do_parse(ByteView payload) {
    const auto received = StructPayload<wire::CloudWeather>::read_exact(payload);
    if (!received) {
        return std::nullopt;
    }
    const CloudWeather weather{.seed = received->seed(),
                               .cover = received->cover(),
                               .layers = {from_wire(received->low()), from_wire(received->high())},
                               .change = received->change(),
                               .change_per_second = received->change_per_second()};
    return weather.is_valid()
               ? std::optional{VWCloudWeatherPacket{received->server_tick(), weather}}
               : std::nullopt;
}

void VWCloudWeatherPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::CloudWeather>::append(
        {weather_.change, to_wire(weather_.layers[0]), to_wire(weather_.layers[1]), server_tick_,
         weather_.seed, weather_.cover, weather_.change_per_second},
        out);
}

}  // namespace vw::packets
