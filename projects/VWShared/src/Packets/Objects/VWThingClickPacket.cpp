#include <VWShared/Packets/Objects/VWThingClickPacket.hpp>

#include <VWSchemas/objects/ThingClick_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <cmath>

namespace vw::packets {

std::optional<VWThingClickPacket> VWThingClickPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ThingClick>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& t = parsed->table();
    if (!std::isfinite(t.value_x()) || !std::isfinite(t.value_y())) {
        return std::nullopt;
    }
    things::ThingClick click{};
    click.thing = ThingId{t.thing()};
    click.part_id = t.part_id();
    if (t.part_name() != nullptr) {
        if (t.part_name()->size() > things::kMaxPartNameBytes) {
            return std::nullopt;
        }
        click.part_name.assign(t.part_name()->c_str(), t.part_name()->size());
    }
    if (t.action() != nullptr) {
        if (t.action()->size() > things::kMaxPartNameBytes) {
            return std::nullopt;
        }
        click.action.assign(t.action()->c_str(), t.action()->size());
    }
    click.value_x = t.value_x();
    click.value_y = t.value_y();
    return VWThingClickPacket{std::move(click)};
}

void VWThingClickPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto name = builder.CreateString(click_.part_name);
    const auto action = click_.action.empty() ? 0 : builder.CreateString(click_.action);
    const auto root = wire::CreateThingClick(
        builder, static_cast<std::uint64_t>(click_.thing), click_.part_id, name, action,
        click_.value_x, click_.value_y);
    TablePayload<wire::ThingClick>::append(builder, root, out);
}

}  // namespace vw::packets
