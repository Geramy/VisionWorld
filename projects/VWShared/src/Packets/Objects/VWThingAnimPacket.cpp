#include <VWShared/Packets/Objects/VWThingAnimPacket.hpp>

#include <VWSchemas/objects/ThingAnim_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>

#include <cmath>
#include <vector>

namespace vw::packets {
namespace {

bool is_sane(float v) { return std::isfinite(v) && std::fabs(v) <= 10'000.0F; }

}  // namespace

std::optional<VWThingAnimPacket> VWThingAnimPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::ThingAnim>::parse(payload);
    if (!parsed) {
        return std::nullopt;
    }
    const auto& t = parsed->table();
    if (!std::isfinite(t.server_time())) {
        return std::nullopt;
    }
    things::ThingAnimState state{};
    state.thing = ThingId{t.thing()};
    state.disabled_parts_mask = t.disabled_parts_mask();
    state.server_time = t.server_time();
    if (t.animations() != nullptr) {
        if (t.animations()->size() > things::kMaxActiveAnims) {
            return std::nullopt;
        }
        state.animations.reserve(t.animations()->size());
        for (const auto* a : *t.animations()) {
            if (a == nullptr || a->name() == nullptr ||
                a->name()->size() > things::kMaxPartNameBytes ||
                !std::isfinite(a->started_at()) || !is_sane(a->speed())) {
                return std::nullopt;
            }
            state.animations.push_back({.name = a->name()->str(),
                                        .started_at = a->started_at(),
                                        .speed = a->speed(),
                                        .loop = a->loop()});
        }
    }
    if (t.overrides() != nullptr) {
        if (t.overrides()->size() > things::kMaxPartOverrides) {
            return std::nullopt;
        }
        state.overrides.reserve(t.overrides()->size());
        for (const auto* o : *t.overrides()) {
            if (o == nullptr || !is_sane(o->px()) || !is_sane(o->py()) || !is_sane(o->pz()) ||
                !is_sane(o->rx()) || !is_sane(o->ry()) || !is_sane(o->rz())) {
                return std::nullopt;
            }
            state.overrides.push_back({.part_id = o->part_id(),
                                       .px = o->px(),
                                       .py = o->py(),
                                       .pz = o->pz(),
                                       .rx = o->rx(),
                                       .ry = o->ry(),
                                       .rz = o->rz()});
        }
    }
    return VWThingAnimPacket{std::move(state)};
}

void VWThingAnimPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<flatbuffers::Offset<wire::ThingAnimClipWire>> anims;
    anims.reserve(state_.animations.size());
    for (const auto& a : state_.animations) {
        anims.push_back(wire::CreateThingAnimClipWire(builder, builder.CreateString(a.name),
                                                      a.started_at, a.speed, a.loop));
    }
    std::vector<flatbuffers::Offset<wire::ThingPartOverrideWire>> overrides;
    overrides.reserve(state_.overrides.size());
    for (const auto& o : state_.overrides) {
        overrides.push_back(wire::CreateThingPartOverrideWire(builder, o.part_id, o.px, o.py, o.pz,
                                                              o.rx, o.ry, o.rz));
    }
    const auto root = wire::CreateThingAnim(
        builder, static_cast<std::uint64_t>(state_.thing), state_.disabled_parts_mask,
        state_.server_time, builder.CreateVector(anims), builder.CreateVector(overrides));
    TablePayload<wire::ThingAnim>::append(builder, root, out);
}

}  // namespace vw::packets
