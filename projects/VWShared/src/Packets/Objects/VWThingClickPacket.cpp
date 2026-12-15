#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>

#include <VWSchemas/objects/ThingClick_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

namespace vw::packets {

std::optional<VWThingClickPacket> VWThingClickPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ThingClick>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& t = parsed->table();
    things::ThingClick click{};
    click.thing = ThingId{t.thing()};
    click.part_id = t.part_id();
    if (t.part_name() != nullptr) {
        if (t.part_name()->size() > things::kMaxPartNameBytes) {
            return std::nullopt;
        }
        click.part_name.assign(t.part_name()->c_str(), t.part_name()->size());
    }
    return VWThingClickPacket{std::move(click)};
}

void VWThingClickPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto name = builder.CreateString(click_.part_name);
    const auto root = wire::CreateThingClick(
        builder, static_cast<std::uint64_t>(click_.thing), click_.part_id, name);
    TablePayload<wire::ThingClick>::append(builder, root, out);
}

}  // namespace vw::packets
