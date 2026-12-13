#include <VWShared/Packets/Inventory/VWInventoryReadPacket.hpp>

#include <VWSchemas/inventory/InventoryContent_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWInventoryReadPacket> VWInventoryReadPacket::do_parse(ByteView payload) {
    const auto read = StructPayload<wire::InventoryRead>::read_exact(payload);
    return read ? std::optional{VWInventoryReadPacket{read->request(),
                                                      inventory::EntryId{read->item()}}}
                : std::nullopt;
}

void VWInventoryReadPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::InventoryRead>::append({static_cast<std::uint64_t>(item_), request_}, out);
}

}  // namespace vw::packets
