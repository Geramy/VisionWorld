#include <VWShared/Packets/Terrain/VWTerrainChunkPacket.hpp>

#include <VWSchemas/terrain/TerrainChunk_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Terrain/HeightCodec.hpp>

#include <span>
#include <utility>

namespace vw::packets {

VWTerrainChunkPacket::VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk)
    : VWTerrainChunkPacket(chunk, HeightCodec::pack(chunk->heights())) {}

VWTerrainChunkPacket::VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk,
                                           ByteBuffer packed_heights)
    : chunk_(std::move(chunk)),
      packed_heights_(std::make_shared<const ByteBuffer>(std::move(packed_heights))) {}

std::optional<VWTerrainChunkPacket> VWTerrainChunkPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::TerrainChunk>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    const TerrainChunkId id{.x = table.id()->x(), .z = table.id()->z()};
    const auto packed = std::as_bytes(std::span{table.heights()->data(), table.heights()->size()});
    auto heights = HeightCodec::unpack(packed);
    if (!id.is_valid() || !heights) {
        return std::nullopt;
    }
    return VWTerrainChunkPacket{
        std::make_shared<const TerrainChunk>(id, table.version(), std::move(*heights)),
        ByteBuffer{packed.begin(), packed.end()}};
}

void VWTerrainChunkPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder{packed_size() + 64};
    const auto heights = builder.CreateVector(
        reinterpret_cast<const std::uint8_t*>(packed_heights_->data()), packed_heights_->size());
    const wire::TerrainChunkId id{chunk_->id().x, chunk_->id().z};
    TablePayload<wire::TerrainChunk>::append(
        builder, wire::CreateTerrainChunk(builder, &id, chunk_->version(), heights), out);
}

}  // namespace vw::packets
