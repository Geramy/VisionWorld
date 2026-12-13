#include <VWShared/Packets/Land/VWLandAccessPacket.hpp>

#include <VWSchemas/land/LandAccess_generated.h>
#include <VWShared/Packets/Core/TablePayload.hpp>
#include <VWShared/Packets/Land/LandWire.hpp>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace vw::packets {
namespace {

/// Takes names one after the other from where they were written together.
class NameReader {
public:
    explicit NameReader(const flatbuffers::Vector<std::uint8_t>* names) {
        if (names != nullptr) {
            rest_ = {reinterpret_cast<const char*>(names->data()), names->size()};
        }
    }

    std::string take(std::size_t size) {
        is_short_ = is_short_ || size > rest_.size();
        const auto name = rest_.substr(0, size);
        rest_.remove_prefix(name.size());
        return std::string{name};
    }
    /// All names were there, and nothing else.
    [[nodiscard]] bool fits() const { return !is_short_ && rest_.empty(); }

private:
    std::string_view rest_;
    bool is_short_ = false;
};

/// Puts names together. One that is too long is left out.
std::uint8_t add_name(const std::string& name, std::vector<std::uint8_t>& names) {
    const auto size = name.size() <= 0xFF ? name.size() : 0;
    names.insert(names.end(), name.begin(), name.begin() + static_cast<std::ptrdiff_t>(size));
    return static_cast<std::uint8_t>(size);
}

}  // namespace

std::optional<VWLandAccessPacket> VWLandAccessPacket::do_parse(ByteView payload) {
    const auto parsed = TablePayload<wire::LandAccess>::parse(payload);
    if (!parsed || !LandWire::is_refusal(parsed->table().refusal())) {
        return std::nullopt;
    }
    const auto& table = parsed->table();
    if (const auto refusal = LandWire::read_refusal(table.refusal())) {
        return VWLandAccessPacket{table.request(), *refusal};
    }
    if (table.given() == nullptr || table.bans() == nullptr ||
        table.given()->size() + table.bans()->size() > land::LandAccess::kMaxEntries ||
        !are_aligned(table.given(), table.bans())) {
        return std::nullopt;
    }
    NameReader names{table.names()};
    land::LandAccess access{.area = AreaId{table.area()}, .given = {}, .bans = {}};
    for (const auto* given : *table.given()) {
        const auto to = LandWire::read(given->to());
        if (!to) {
            return std::nullopt;
        }
        access.given.push_back({.to = *to,
                                .grant = {.actions = land::ActionSet::from_bits(given->actions()),
                                          .term = LandWire::read_term(given->until())},
                                .name = names.take(given->name_bytes())});
    }
    for (const auto* ban : *table.bans()) {
        access.bans.push_back({.person = PersonId{ban->person()},
                               .term = LandWire::read_term(ban->until()),
                               .name = names.take(ban->name_bytes())});
    }
    return names.fits() ? std::optional{VWLandAccessPacket{table.request(), std::move(access)}}
                        : std::nullopt;
}

void VWLandAccessPacket::do_write(ByteBuffer& out) const {
    flatbuffers::FlatBufferBuilder builder;
    if (refusal_) {
        TablePayload<wire::LandAccess>::append(
            builder,
            wire::CreateLandAccess(builder, request_, LandWire::write_refusal(refusal_)), out);
        return;
    }
    std::vector<std::uint8_t> names;
    std::vector<wire::AccessGiven> given;
    for (const auto& one : access_.given) {
        given.emplace_back(LandWire::write(one.to), LandWire::write(one.grant.term),
                           one.grant.actions.bits(), add_name(one.name, names));
    }
    std::vector<wire::AccessBan> bans;
    for (const auto& ban : access_.bans) {
        bans.emplace_back(static_cast<std::uint64_t>(ban.person), LandWire::write(ban.term),
                          add_name(ban.name, names));
    }
    const auto all_given = builder.CreateVectorOfStructs(given);
    const auto all_bans = builder.CreateVectorOfStructs(bans);
    const auto all_names = builder.CreateVector(names);
    const auto root =
        wire::CreateLandAccess(builder, request_, 0, static_cast<std::uint64_t>(access_.area),
                               all_given, all_bans, all_names);
    TablePayload<wire::LandAccess>::append(builder, root, out);
}

}  // namespace vw::packets
