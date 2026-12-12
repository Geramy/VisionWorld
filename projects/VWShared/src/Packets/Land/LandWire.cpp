#include <VWShared/Packets/Land/LandWire.hpp>

#include <algorithm>
#include <array>
#include <variant>

namespace vw::packets {

wire::LandOwner LandWire::write(const land::LandOwner& owner) {
    return std::visit(
        [&](auto id) {
            return wire::LandOwner{static_cast<std::uint64_t>(id),
                                   std::holds_alternative<GroupId>(owner)};
        },
        owner);
}

land::LandOwner LandWire::read(const wire::LandOwner& owner) {
    return owner.is_group() ? land::LandOwner{GroupId{owner.id()}}
                            : land::LandOwner{PersonId{owner.id()}};
}

wire::Subject LandWire::write(const land::Subject& subject) {
    struct Visitor {
        static wire::Subject with(SubjectKind kind, std::uint64_t id = 0, std::uint32_t role = 0) {
            return {id, role, static_cast<std::uint8_t>(kind)};
        }

        wire::Subject operator()(PersonId person) const {
            return with(SubjectKind::Person, static_cast<std::uint64_t>(person));
        }
        wire::Subject operator()(const land::GroupMembers& members) const {
            const auto group = static_cast<std::uint64_t>(members.group);
            return members.role ? with(SubjectKind::GroupRole, group,
                                       static_cast<std::uint32_t>(*members.role))
                                : with(SubjectKind::Group, group);
        }
        wire::Subject operator()(const land::OwnersFriends&) const {
            return with(SubjectKind::OwnersFriends);
        }
        wire::Subject operator()(const land::Neighbours& neighbours) const {
            return with(SubjectKind::Neighbours, static_cast<std::uint64_t>(neighbours.region));
        }
        wire::Subject operator()(const land::Everyone&) const {
            return with(SubjectKind::Everyone);
        }
    };
    return std::visit(Visitor{}, subject);
}

std::optional<land::Subject> LandWire::read(const wire::Subject& subject) {
    switch (SubjectKind{subject.kind()}) {
        case SubjectKind::Person:
            return PersonId{subject.id()};
        case SubjectKind::Group:
            return land::GroupMembers{.group = GroupId{subject.id()}, .role = std::nullopt};
        case SubjectKind::GroupRole:
            return land::GroupMembers{.group = GroupId{subject.id()},
                                      .role = land::RoleId{subject.role()}};
        case SubjectKind::OwnersFriends:
            return land::OwnersFriends{};
        case SubjectKind::Neighbours:
            return land::Neighbours{.region = AreaId{subject.id()}};
        case SubjectKind::Everyone:
            return land::Everyone{};
    }
    return std::nullopt;
}

wire::Tiles LandWire::write(const land::TileSet& tiles) { return wire::Tiles{tiles.rows()}; }

land::TileSet LandWire::read(const wire::Tiles& tiles) {
    std::array<land::TileSet::Row, land::Tile::kPerSide> rows{};
    std::ranges::copy(*tiles.rows(), rows.begin());
    return land::TileSet::from_rows(rows);
}

std::int64_t LandWire::write(const land::Term& term) {
    return term.until ? std::int64_t{term.until->time_since_epoch().count()} : 0;
}

land::Term LandWire::read_term(std::int64_t until) {
    return {.until = until == 0 ? std::nullopt
                                : std::optional{land::Time{std::chrono::seconds{until}}}};
}

}  // namespace vw::packets
