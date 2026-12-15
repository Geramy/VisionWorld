#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>

#include <VWSchemas/objects/ThingRequest_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Packets/Objects/ThingWire.hpp>

namespace vw::packets {
namespace {

/// `Deed` places or changes a thing.
template <typename Deed>
std::optional<ThingWire::Body> body_of(const Deed& deed) {
    if (deed.model() == nullptr) {
        return ThingWire::read(*deed.body(), {});
    }
    const auto model = ModelWire::read(*deed.model());
    return model ? ThingWire::read(*deed.body(), {&*model, 1}) : std::nullopt;
}

std::optional<things::ThingRequest> read(const wire::ThingRequest& request) {
    switch (request.deed_type()) {
        case wire::ThingDeed::PlaceThing: {
            const auto& place = *request.deed_as_PlaceThing();
            const auto city = LandWire::read(*place.city());
            const auto body = body_of(place);
            const auto hold = things::unpack_hold(place.hold());
            const auto collision = things::unpack_collision(place.hold());
            const bool bad_bits = (place.hold() & ~(things::kHoldMask | things::kCollisionMask)) != 0U;
            return city && body && !bad_bits && things::is_valid(hold) && things::is_valid(collision)
                       ? std::optional{things::PlaceThing{.city = *city,
                                                          .form = body->form,
                                                          .pose = body->pose,
                                                          .hold = hold,
                                                          .interactable = place.interactable(),
                                                          .collision = collision}}
                       : std::nullopt;
        }
        case wire::ThingDeed::ChangeThing: {
            const auto& change = *request.deed_as_ChangeThing();
            const auto body = body_of(change);
            const auto hold = things::unpack_hold(change.hold());
            const auto collision = things::unpack_collision(change.hold());
            const bool bad_bits = (change.hold() & ~(things::kHoldMask | things::kCollisionMask)) != 0U;
            return body && !bad_bits && things::is_valid(hold) && things::is_valid(collision)
                       ? std::optional{things::ChangeThing{.thing = ThingId{change.thing()},
                                                           .form = body->form,
                                                           .pose = body->pose,
                                                           .hold = hold,
                                                           .interactable = change.interactable(),
                                                           .collision = collision}}
                       : std::nullopt;
        }
        case wire::ThingDeed::RemoveThing:
            return things::RemoveThing{.thing = ThingId{request.deed_as_RemoveThing()->thing()}};
        default:
            return std::nullopt;
    }
}

struct Writer {
    [[nodiscard]] static std::optional<wire::ModelForm> written(const ModelList& models) {
        return models.models().empty() ? std::nullopt
                                       : std::optional{ModelWire::write(models.models().front())};
    }
    template <typename Table>
    [[nodiscard]] auto finish(flatbuffers::Offset<Table> deed) const {
        return wire::CreateThingRequest(builder, request,
                                        wire::ThingDeedTraits<Table>::enum_value, deed.Union());
    }

    auto operator()(const things::PlaceThing& place) const {
        const auto city = LandWire::write(place.city);
        ModelList models;
        const auto body = ThingWire::write(place.form, place.pose, models);
        const auto model = written(models);
        return finish(wire::CreatePlaceThing(
            builder, &city, &body, model ? &*model : nullptr,
            things::pack_hold(place.hold, false, place.collision), place.interactable));
    }
    auto operator()(const things::ChangeThing& change) const {
        ModelList models;
        const auto body = ThingWire::write(change.form, change.pose, models);
        const auto model = written(models);
        return finish(wire::CreateChangeThing(
            builder, static_cast<std::uint64_t>(change.thing), &body, model ? &*model : nullptr,
            things::pack_hold(change.hold, false, change.collision), change.interactable));
    }
    auto operator()(const things::RemoveThing& remove) const {
        return finish(
            wire::CreateRemoveThing(builder, static_cast<std::uint64_t>(remove.thing)));
    }

    flatbuffers::FlatBufferBuilder& builder;
    std::uint32_t request;
};

}  // namespace

std::optional<VWThingRequestPacket> VWThingRequestPacket::do_parse(ByteView payload) {
    const auto request = TablePayload<wire::ThingRequest>::parse(payload);
    const auto deed = request ? read(request->table()) : std::nullopt;
    return deed ? std::optional{VWThingRequestPacket{request->table().request(), *deed}}
                : std::nullopt;
}

void VWThingRequestPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto root = std::visit(Writer{builder, request_}, deed_);
    TablePayload<wire::ThingRequest>::append(builder, root, out);
}

}  // namespace vw::packets
