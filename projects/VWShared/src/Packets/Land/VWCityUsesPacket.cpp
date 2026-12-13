#include <VWShared/Packets/Land/VWCityUsesPacket.hpp>

#include <VWSchemas/land/CityUses_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

namespace vw::packets {

std::optional<VWCityUsesPacket> VWCityUsesPacket::do_parse(ByteView payload) {
    const auto read = TablePayload<wire::CityUses>::parse(payload);
    if (!read) {
        return std::nullopt;
    }
    auto uses = std::make_shared<land::CityUses>();
    if (const auto* cities = read->table().cities()) {
        if (cities->size() > land::CityUses::kMostCities || !are_aligned(cities)) {
            return std::nullopt;
        }
        uses->cities.reserve(cities->size());
        for (const auto* city : *cities) {
            const auto place = LandWire::read(city->place());
            if (!place || city->use() > static_cast<std::uint8_t>(land::CityUse::KeptForAll)) {
                return std::nullopt;
            }
            uses->cities.push_back({.place = *place, .use = land::CityUse{city->use()}});
        }
    }
    return VWCityUsesPacket{read->table().request(), std::move(uses)};
}

void VWCityUsesPacket::do_write(ByteBuffer& out) const {
    std::vector<wire::CityOnMap> cities;
    cities.reserve(uses_->cities.size());
    for (const auto& [place, use] : uses_->cities) {
        cities.emplace_back(LandWire::write(place), static_cast<std::uint8_t>(use));
    }
    flatbuffers::FlatBufferBuilder builder;
    const auto root =
        wire::CreateCityUses(builder, request_, builder.CreateVectorOfStructs(cities));
    TablePayload<wire::CityUses>::append(builder, root, out);
}

}  // namespace vw::packets
