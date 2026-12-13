#include <VWShared/Packets/Inventory/VWInventoryContentPacket.hpp>

#include <VWSchemas/inventory/InventoryContent_generated.h>
#include <VWShared/Inventory/SmallContent.hpp>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWInventoryContentPacket> VWInventoryContentPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::InventoryContent>::parse(payload);
    if (!parsed || parsed->table().bytes()->size() > inventory::SmallContent::kMaxBytes) {
        return std::nullopt;
    }
    const auto& bytes = *parsed->table().bytes();
    const auto view = std::as_bytes(std::span{bytes.data(), bytes.size()});
    return VWInventoryContentPacket{parsed->table().request(), {view.begin(), view.end()}};
}

void VWInventoryContentPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto bytes = builder.CreateVector(
        reinterpret_cast<const std::uint8_t*>(bytes_.data()), bytes_.size());
    TablePayload<wire::InventoryContent>::append(
        builder, wire::CreateInventoryContent(builder, request_, bytes), out);
}

}  // namespace vw::packets
