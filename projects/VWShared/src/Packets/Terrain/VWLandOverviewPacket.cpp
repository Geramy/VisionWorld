#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>

#include <VWSchemas/terrain/LandOverview_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Terrain/PieceWire.hpp>

#include <utility>

namespace vw::packets {

VWLandOverviewPacket::VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land)
    : VWLandOverviewPacket(land, PackedLand{land->heights(), land->water().get()}) {}

VWLandOverviewPacket::VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land,
                                           PackedLand packed)
    : tile_(land->id()), land_(std::move(land)), packed_(std::move(packed)) {}

std::optional<VWLandOverviewPacket> VWLandOverviewPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::LandOverview>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    const auto id = PieceWire::read(*table.tile());
    if (table.heights() == nullptr) {
        return VWLandOverviewPacket{id};
    }
    PackedLand packed{*table.heights(), table.water()};
    auto land = packed.unpack(TerrainChunk::kWaterSamplesPerSide);
    if (!id.is_valid() || !land) {
        return std::nullopt;
    }
    return VWLandOverviewPacket{
        std::make_shared<const OverviewTile>(id, table.version(), std::move(land->heights),
                                             std::move(land->water)),
        std::move(packed)};
}

void VWLandOverviewPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder{packed_size() + 64};
    const auto id = PieceWire::write(tile_);
    const auto heights = packed_.write_heights(builder);
    const auto water = packed_.write_water(builder);
    TablePayload<wire::LandOverview>::append(
        builder,
        wire::CreateLandOverview(builder, &id, land_ ? land_->version() : 0, heights, water), out);
}

}  // namespace vw::packets
