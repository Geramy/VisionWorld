#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>

#include <VWSchemas/terrain/LandOverview_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Terrain/HeightCodec.hpp>

#include <span>
#include <utility>

namespace vw::packets {

VWLandOverviewPacket::VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land)
    : VWLandOverviewPacket(land, HeightCodec::pack(land->heights())) {}

VWLandOverviewPacket::VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land,
                                           ByteBuffer packed_heights)
    : tile_(land->id()),
      land_(std::move(land)),
      packed_heights_(std::make_shared<const ByteBuffer>(std::move(packed_heights))) {}

std::optional<VWLandOverviewPacket> VWLandOverviewPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::LandOverview>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    const OverviewTileId id{
        .level = table.tile()->level(), .x = table.tile()->x(), .z = table.tile()->z()};
    if (table.heights() == nullptr) {
        return VWLandOverviewPacket{id};
    }
    const auto packed = std::as_bytes(std::span{table.heights()->data(), table.heights()->size()});
    auto heights = HeightCodec::unpack(packed);
    if (!id.is_valid() || !heights) {
        return std::nullopt;
    }
    return VWLandOverviewPacket{
        std::make_shared<const OverviewTile>(id, table.version(), std::move(*heights)),
        ByteBuffer{packed.begin(), packed.end()}};
}

void VWLandOverviewPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder{packed_size() + 64};
    const wire::OverviewTileId id{tile_.level, tile_.x, tile_.z};
    flatbuffers::Offset<flatbuffers::Vector<std::uint8_t>> heights;
    if (land_) {
        heights = builder.CreateVector(
            reinterpret_cast<const std::uint8_t*>(packed_heights_->data()), packed_heights_->size());
    }
    TablePayload<wire::LandOverview>::append(
        builder,
        wire::CreateLandOverview(builder, &id, land_ ? land_->version() : 0, heights), out);
}

}  // namespace vw::packets
