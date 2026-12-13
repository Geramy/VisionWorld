#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>

#include <VWSchemas/inventory/InventoryLook_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <string>
#include <variant>

namespace vw::packets {

std::optional<VWInventoryLookPacket> VWInventoryLookPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::InventoryLook>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    const auto* search = table.search();
    switch (table.kind()) {
        case 0:
            return VWInventoryLookPacket{table.look(), inventory::LookAway{}};
        case 1:
            return VWInventoryLookPacket{
                table.look(), inventory::OpenFolder{inventory::EntryId{table.folder()}}};
        case 2:
            return search != nullptr && search->size() <= kMaxSearchBytes
                       ? std::optional{VWInventoryLookPacket{table.look(),
                                                             inventory::SearchFor{search->str()}}}
                       : std::nullopt;
        default:
            return std::nullopt;
    }
}

void VWInventoryLookPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto* open = std::get_if<inventory::OpenFolder>(&what_);
    const auto* search = std::get_if<inventory::SearchFor>(&what_);
    const auto text = search == nullptr ? flatbuffers::Offset<flatbuffers::String>{}
                                        : builder.CreateString(search->text);
    const auto folder = open == nullptr ? 0 : static_cast<std::uint64_t>(open->folder);
    const auto root = wire::CreateInventoryLook(
        builder, request_, static_cast<std::uint8_t>(what_.index()), folder, text);
    TablePayload<wire::InventoryLook>::append(builder, root, out);
}

}  // namespace vw::packets
