#include <VWShared/Packets/Land/VWOwnLandPacket.hpp>

#include <VWSchemas/land/OwnLand_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

#include <algorithm>

namespace vw::packets {

std::vector<VWOwnLandPacket> VWOwnLandPacket::parts_of(const std::vector<land::OwnArea>& areas) {
    std::vector<VWOwnLandPacket> parts;
    auto rest = areas.begin();
    do {
        const auto size =
            std::min<std::ptrdiff_t>(areas.end() - rest, std::ptrdiff_t{kMaxAreasPerPart});
        parts.push_back({parts.empty(), rest + size == areas.end(), {rest, rest + size}});
        rest += size;
    } while (rest != areas.end());
    return parts;
}

std::optional<VWOwnLandPacket> VWOwnLandPacket::do_parse(ByteView payload) {
    const auto land = TablePayload<wire::OwnLand>::parse(payload);
    if (!land || land->table().areas()->size() > kMaxAreasPerPart) {
        return std::nullopt;
    }
    std::vector<land::OwnArea> areas;
    areas.reserve(land->table().areas()->size());
    for (const auto* area : *land->table().areas()) {
        const auto place = LandWire::read(*area->place());
        if (!place) {
            return std::nullopt;
        }
        areas.push_back({.area = AreaId{area->area()},
                         .city = AreaId{area->city()},
                         .place = *place,
                         .group = area->group() == 0 ? std::nullopt
                                                     : std::optional{GroupId{area->group()}},
                         .tiles = area->tiles() == nullptr ? land::TileSet::whole_city()
                                                           : LandWire::read(*area->tiles())});
    }
    return VWOwnLandPacket{land->table().is_first(), land->table().is_last(), std::move(areas)};
}

void VWOwnLandPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::OwnArea>> areas;
    areas.reserve(areas_.size());
    for (const auto& area : areas_) {
        const auto place = LandWire::write(area.place);
        const auto tiles = LandWire::write(area.tiles);
        areas.push_back(wire::CreateOwnArea(
            builder, static_cast<std::uint64_t>(area.area), static_cast<std::uint64_t>(area.city),
            &place, static_cast<std::uint64_t>(area.group.value_or(GroupId{})),
            area.is_whole_city() ? nullptr : &tiles));
    }
    const auto root =
        wire::CreateOwnLand(builder, is_first_, is_last_, builder.CreateVector(areas));
    TablePayload<wire::OwnLand>::append(builder, root, out);
}

}  // namespace vw::packets
