#include <VWShared/Packets/Land/VWCityPacket.hpp>

#include <VWSchemas/land/City_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

#include <algorithm>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::packets {
namespace {

constexpr std::uint16_t kNoOwner = 0xFFFF;

/// False when the names do not match.
bool read_owners(const wire::City& city, land::CityPlan& plan) {
    std::string_view names;
    if (city.names() != nullptr) {
        names = {reinterpret_cast<const char*>(city.names()->data()), city.names()->size()};
    }
    for (const auto* owner : *city.owners()) {
        if (owner->name_bytes() > names.size()) {
            return false;
        }
        const wire::LandOwner who{owner->id(), owner->is_group()};
        plan.owners.push_back({.who = LandWire::read(who),
                               .name = std::string{names.substr(0, owner->name_bytes())}});
        names.remove_prefix(owner->name_bytes());
    }
    return names.empty();
}

bool read_areas(const wire::City& city, land::CityPlan& plan) {
    for (const auto* area : *city.areas()) {
        if (area->owner() != kNoOwner && area->owner() >= plan.owners.size()) {
            return false;
        }
        plan.areas.push_back({.id = AreaId{area->area()},
                              .owner = area->owner() == kNoOwner ? std::nullopt
                                                                 : std::optional{area->owner()},
                              .is_road = area->is_road()});
    }
    if (plan.areas.size() == 1) {
        return city.tiles() == nullptr;
    }
    if (city.tiles() == nullptr || city.tiles()->size() != land::Tile::kPerCity) {
        return false;
    }
    plan.tiles.assign(city.tiles()->begin(), city.tiles()->end());
    return std::ranges::all_of(plan.tiles, [&](auto area) { return area < plan.areas.size(); });
}

}  // namespace

std::optional<VWCityPacket> VWCityPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::City>::parse(payload);
    const auto place = parsed ? LandWire::read(*parsed->table().place()) : std::nullopt;
    if (!place) {
        return std::nullopt;
    }
    const auto& city = parsed->table();
    auto plan = std::make_shared<land::CityPlan>();
    plan->place = *place;
    plan->city = AreaId{city.city()};
    if (city.city() == 0) {
        return VWCityPacket{std::move(plan)};
    }
    const auto is_whole = city.name() != nullptr && city.areas() != nullptr &&
                          city.owners() != nullptr && city.areas()->size() > 0 &&
                          city.areas()->size() <= land::CityPlan::kMaxAreas &&
                          city.owners()->size() <= city.areas()->size() &&
                          are_aligned(city.areas(), city.owners());
    if (!is_whole || !read_owners(city, *plan) || !read_areas(city, *plan)) {
        return std::nullopt;
    }
    plan->name = city.name()->str();
    return VWCityPacket{std::move(plan)};
}

void VWCityPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    const auto place = LandWire::write(plan_->place);
    if (!plan_->is_claimed()) {
        TablePayload<wire::City>::append(builder, wire::CreateCity(builder, &place), out);
        return;
    }
    std::vector<std::uint8_t> names;
    std::vector<wire::CityOwner> owners;
    for (const auto& owner : plan_->owners) {
        const auto who = LandWire::write(owner.who);
        const auto fits = owner.name.size() <= 0xFF &&
                          names.size() + owner.name.size() <= kMaxNameBytes;
        const auto size = fits ? owner.name.size() : 0;
        names.insert(names.end(), owner.name.begin(),
                     owner.name.begin() + static_cast<std::ptrdiff_t>(size));
        owners.emplace_back(who.id(), who.is_group(), static_cast<std::uint8_t>(size));
    }
    std::vector<wire::CityArea> areas;
    for (const auto& area : plan_->areas) {
        areas.emplace_back(static_cast<std::uint64_t>(area.id), area.owner.value_or(kNoOwner),
                           area.is_road);
    }
    const auto name = builder.CreateString(plan_->name);
    const auto all_areas = builder.CreateVectorOfStructs(areas);
    const auto all_owners = builder.CreateVectorOfStructs(owners);
    const auto all_names = builder.CreateVector(names);
    const auto tiles = plan_->tiles.empty() ? 0 : builder.CreateVector(plan_->tiles);
    const auto root = wire::CreateCity(builder, &place, static_cast<std::uint64_t>(plan_->city),
                                       name, all_areas, all_owners, all_names, tiles);
    TablePayload<wire::City>::append(builder, root, out);
}

}  // namespace vw::packets
