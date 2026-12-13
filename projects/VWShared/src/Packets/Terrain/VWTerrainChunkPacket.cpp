#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>

#include <VWSchemas/terrain/TerrainChunk_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Terrain/PieceWire.hpp>

#include <utility>

namespace vw::packets {

VWTerrainChunkPacket::VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk)
    : VWTerrainChunkPacket(chunk, PackedLand{chunk->heights(), chunk->water().get()}) {}

VWTerrainChunkPacket::VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk,
                                           PackedLand packed)
    : chunk_(std::move(chunk)), packed_(std::move(packed)) {}

std::optional<VWTerrainChunkPacket> VWTerrainChunkPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::TerrainChunk>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    const auto id = PieceWire::read(*table.id());
    PackedLand packed{*table.heights(), table.water()};
    auto land = packed.unpack(TerrainChunk::kWaterSamplesPerSide);
    if (!id.is_valid() || id.level != globe::PieceId::kFinest || !land) {
        return std::nullopt;
    }
    return VWTerrainChunkPacket{
        std::make_shared<const TerrainChunk>(id, table.version(), std::move(land->heights),
                                             std::move(land->water)),
        std::move(packed)};
}

void VWTerrainChunkPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder{packed_size() + 64};
    const auto heights = packed_.write_heights(builder);
    const auto water = packed_.write_water(builder);
    const auto id = PieceWire::write(chunk_->id());
    TablePayload<wire::TerrainChunk>::append(
        builder, wire::CreateTerrainChunk(builder, &id, chunk_->version(), heights, water), out);
}

}  // namespace vw::packets
