#include <VWShared/Packets/Inventory/VWGiftsPacket.hpp>

#include <VWSchemas/inventory/Gifts_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWGiftsPacket> VWGiftsPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::Gifts>::parse(payload);
    if (!parsed || parsed->table().gifts()->size() > kMaxGifts) {
        return std::nullopt;
    }
    std::vector<inventory::ShownGift> gifts;
    for (const auto* row : *parsed->table().gifts()) {
        if (row->kind() > static_cast<std::uint8_t>(inventory::kLastEntryKind)) {
            return std::nullopt;
        }
        gifts.push_back({.id = inventory::GiftId{row->id()},
                         .giver = PersonId{row->giver()},
                         .giver_name = row->giver_name()->str(),
                         .kind = inventory::EntryKind{row->kind()},
                         .name = row->name()->str(),
                         .count = row->count()});
    }
    return VWGiftsPacket{std::move(gifts)};
}

void VWGiftsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::WaitingGift>> rows;
    for (const auto& gift : gifts_) {
        const auto giver = builder.CreateString(gift.giver_name);
        const auto name = builder.CreateString(gift.name);
        rows.push_back(wire::CreateWaitingGift(
            builder, static_cast<std::uint64_t>(gift.id), static_cast<std::uint64_t>(gift.giver),
            giver, static_cast<std::uint8_t>(gift.kind), name, gift.count));
    }
    const auto all = builder.CreateVector(rows);
    TablePayload<wire::Gifts>::append(builder, wire::CreateGifts(builder, all), out);
}

}  // namespace vw::packets
