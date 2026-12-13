#include <VWShared/Packets/Objects/VWThingsPacket.hpp>

#include <VWSchemas/objects/Things_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>
#include <VWShared/Packets/Objects/ModelWire.hpp>
#include <VWShared/Packets/Objects/ThingWire.hpp>

#include <algorithm>
#include <cstdint>
#include <iterator>

namespace vw::packets {

std::optional<VWThingsPacket> VWThingsPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::Things>::parse(payload);
    if (!parsed || parsed->table().square() >= things::ThingSquare::kPerCity) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    if (!are_aligned(table.things(), table.gone())) {
        return std::nullopt;
    }
    const auto city = LandWire::read(*table.city());
    if (!city) {
        return std::nullopt;
    }
    News news{.square = things::ThingSquare::from_index(*city, table.square()),
              .starts_over = table.starts_over()};
    std::vector<things::ModelForm> models;
    if (table.models() != nullptr) {
        for (const auto* written : *table.models()) {
            const auto model = ModelWire::read(*written);
            if (!model) {
                return std::nullopt;
            }
            models.push_back(*model);
        }
    }
    if (table.things() != nullptr) {
        news.things.reserve(table.things()->size());
        for (const auto* written : *table.things()) {
            const auto thing = ThingWire::read(*written, models);
            if (!thing) {
                return std::nullopt;
            }
            news.things.push_back(*thing);
        }
    }
    if (table.gone() != nullptr) {
        news.gone.reserve(table.gone()->size());
        for (const auto id : *table.gone()) {
            news.gone.push_back(ThingId{id});
        }
    }
    if (table.owners() != nullptr) {
        for (const auto* owner : *table.owners()) {
            news.owners.emplace(PersonId{owner->person()}, owner->name()->str());
        }
    }
    return VWThingsPacket{std::move(news)};
}

void VWThingsPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    std::vector<wire::Thing> things;
    things.reserve(news_.things.size());
    ModelList named;
    for (const auto& thing : news_.things) {
        things.push_back(ThingWire::write(thing, named));
    }
    std::vector<wire::ModelForm> models;
    std::ranges::transform(named.models(), std::back_inserter(models), &ModelWire::write);
    std::vector<std::uint64_t> gone;
    gone.reserve(news_.gone.size());
    for (const auto id : news_.gone) {
        gone.push_back(static_cast<std::uint64_t>(id));
    }
    const auto all = things.empty() ? 0 : builder.CreateVectorOfStructs(things);
    const auto missing = gone.empty() ? 0 : builder.CreateVector(gone);
    const auto looks = models.empty() ? 0 : builder.CreateVectorOfStructs(models);
    std::vector<flatbuffers::Offset<wire::PersonName>> names;
    for (const auto& [person, name] : news_.owners) {
        names.push_back(wire::CreatePersonName(builder, static_cast<std::uint64_t>(person),
                                               builder.CreateString(name)));
    }
    const auto owners = names.empty() ? 0 : builder.CreateVector(names);
    const auto city = LandWire::write(news_.square.city);
    const auto root =
        wire::CreateThings(builder, &city, static_cast<std::uint8_t>(news_.square.index()),
                           news_.starts_over, all, missing, looks, owners);
    TablePayload<wire::Things>::append(builder, root, out);
}

}  // namespace vw::packets
