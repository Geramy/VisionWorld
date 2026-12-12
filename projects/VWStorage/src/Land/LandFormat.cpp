#include <VWStorage/Land/LandFormat.hpp>

#include <array>

namespace vw::storage {
namespace {

enum class Kind : std::uint8_t { Person = 0, Group = 1, Friends = 2, Neighbours = 3, Everyone = 4 };

LandFormat::SubjectRow row(Kind kind, std::int64_t subject = 0,
                           std::int64_t role = LandFormat::kNoRole) {
    return {.kind = static_cast<std::int64_t>(kind), .subject = subject, .role = role};
}

}  // namespace

ByteBuffer LandFormat::bytes_of(const land::TileSet& tiles) {
    ByteBuffer bytes;
    bytes.reserve(kTileBytes);
    for (const auto tiles_in_row : tiles.rows()) {
        for (unsigned shift = 0; shift < 64; shift += 8) {
            bytes.push_back(static_cast<std::byte>(tiles_in_row >> shift & 0xFFU));
        }
    }
    return bytes;
}

land::TileSet LandFormat::tiles_of(ByteView bytes) {
    std::array<land::TileSet::Row, land::Tile::kPerSide> rows{};
    for (std::size_t i = 0; i < bytes.size() && i < kTileBytes; ++i) {
        rows[i / 8] |= std::to_integer<land::TileSet::Row>(bytes[i]) << (i % 8 * 8);
    }
    return land::TileSet::from_rows(rows);
}

LandFormat::SubjectRow LandFormat::row_of(const land::Subject& subject) {
    struct Visitor {
        SubjectRow operator()(PersonId person) const {
            return row(Kind::Person, static_cast<std::int64_t>(person));
        }
        SubjectRow operator()(const land::GroupMembers& members) const {
            return row(Kind::Group, static_cast<std::int64_t>(members.group),
                       members.role ? static_cast<std::int64_t>(*members.role) : kNoRole);
        }
        SubjectRow operator()(const land::OwnersFriends&) const { return row(Kind::Friends); }
        SubjectRow operator()(const land::Neighbours& neighbours) const {
            return row(Kind::Neighbours, static_cast<std::int64_t>(neighbours.region));
        }
        SubjectRow operator()(const land::Everyone&) const { return row(Kind::Everyone); }
    };
    return std::visit(Visitor{}, subject);
}

land::Subject LandFormat::subject_of(const SubjectRow& row) {
    const auto id = static_cast<std::uint64_t>(row.subject);
    switch (static_cast<Kind>(row.kind)) {
        case Kind::Person: return PersonId{id};
        case Kind::Group:
            return land::GroupMembers{
                GroupId{id}, row.role == kNoRole
                                 ? std::nullopt
                                 : std::optional{static_cast<land::RoleId>(row.role)}};
        case Kind::Friends: return land::OwnersFriends{};
        case Kind::Neighbours: return land::Neighbours{AreaId{id}};
        case Kind::Everyone: break;
    }
    return land::Everyone{};
}

std::optional<land::LandOwner> LandFormat::owner_of(std::optional<PersonId> person,
                                                    std::optional<GroupId> group) {
    if (person) {
        return *person;
    }
    return group ? std::optional<land::LandOwner>{*group} : std::nullopt;
}

}  // namespace vw::storage
