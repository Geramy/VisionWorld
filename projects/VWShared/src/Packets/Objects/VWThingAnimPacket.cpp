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
    if (t.menu_options() != nullptr) {
        if (t.menu_options()->size() > things::kMaxMenuOptions) { return std::nullopt; }
        state.menu_options.reserve(t.menu_options()->size());
        for (const auto* m : *t.menu_options()) {
            if (m == nullptr || m->id() == nullptr || m->label() == nullptr ||
                m->id()->size() > things::kMaxPartNameBytes ||
                m->label()->size() > things::kMaxPartNameBytes ||
                (m->symbol() != nullptr && m->symbol()->size() > things::kMaxPartNameBytes)) {
                return std::nullopt;
            }
            state.menu_options.push_back({.id = m->id()->str(),
                                          .label = m->label()->str(),
                                          .symbol = m->symbol() != nullptr ? m->symbol()->str() : ""});
        }
    }
    if (t.seats() != nullptr) {
        if (t.seats()->size() > things::kMaxSeats) { return std::nullopt; }
        state.seats.reserve(t.seats()->size());
        for (const auto* s : *t.seats()) {
            if (s == nullptr || s->id() == nullptr || s->id()->size() > things::kMaxPartNameBytes ||
                !is_sane(s->ox()) || !is_sane(s->oy()) || !is_sane(s->oz()) || !is_sane(s->yaw_deg())) {
                return std::nullopt;
            }
            state.seats.push_back({.id = s->id()->str(), .ox = s->ox(), .oy = s->oy(), .oz = s->oz(),
                                   .yaw_deg = s->yaw_deg(), .occupant = PlayerId{s->occupant()}});
        }
    }
    if (t.controls() != nullptr) {
        if (t.controls()->size() > things::kMaxPartControls) { return std::nullopt; }
        state.controls.reserve(t.controls()->size());
        for (const auto* c : *t.controls()) {
            if (c == nullptr || c->mode() > static_cast<std::uint8_t>(things::PartControlMode::Dial) ||
                !is_sane(c->min_x()) || !is_sane(c->max_x()) || !is_sane(c->min_y()) ||
                !is_sane(c->max_y()) || !is_sane(c->reach())) {
                return std::nullopt;
            }
            state.controls.push_back({.part_id = c->part_id(),
                                      .mode = static_cast<things::PartControlMode>(c->mode()),
                                      .min_x = c->min_x(), .max_x = c->max_x(),
                                      .min_y = c->min_y(), .max_y = c->max_y(),
                                      .reach = c->reach()});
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
    std::vector<flatbuffers::Offset<wire::ThingMenuOptionWire>> menus;
    menus.reserve(state_.menu_options.size());
    for (const auto& m : state_.menu_options) {
        menus.push_back(wire::CreateThingMenuOptionWire(builder, builder.CreateString(m.id),
                                                        builder.CreateString(m.label),
                                                        builder.CreateString(m.symbol)));
    }
    std::vector<flatbuffers::Offset<wire::ThingSeatWire>> seats;
    seats.reserve(state_.seats.size());
    for (const auto& s : state_.seats) {
        seats.push_back(wire::CreateThingSeatWire(builder, builder.CreateString(s.id),
                                                  s.ox, s.oy, s.oz, s.yaw_deg,
                                                  static_cast<std::uint64_t>(s.occupant)));
    }
    std::vector<flatbuffers::Offset<wire::ThingPartControlWire>> controls;
    controls.reserve(state_.controls.size());
    for (const auto& c : state_.controls) {
        controls.push_back(wire::CreateThingPartControlWire(
            builder, c.part_id, static_cast<std::uint8_t>(c.mode),
            c.min_x, c.max_x, c.min_y, c.max_y, c.reach));
    }
    const auto root = wire::CreateThingAnim(
        builder, static_cast<std::uint64_t>(state_.thing), state_.disabled_parts_mask,
        state_.server_time, builder.CreateVector(anims), builder.CreateVector(overrides),
        menus.empty() ? 0 : builder.CreateVector(menus),
        seats.empty() ? 0 : builder.CreateVector(seats),
        controls.empty() ? 0 : builder.CreateVector(controls));
    TablePayload<wire::ThingAnim>::append(builder, root, out);
}

}  // namespace vw::packets
