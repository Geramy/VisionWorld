#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Land/Grant.hpp>
#include <VWShared/Land/LandOwner.hpp>
#include <VWShared/Land/Subject.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Land/TileSet.hpp>

#include <string>
#include <variant>

namespace vw::land {

/// Nobody owns the place yet.
struct ClaimCity {
    [[nodiscard]] bool operator==(const ClaimCity&) const = default;

    CityPlace place;
    std::string name;
};

/// Makes the piece a parcel of its own, with the same owner.
struct SplitArea {
    [[nodiscard]] bool operator==(const SplitArea&) const = default;

    AreaId area{};
    TileSet piece;
};

/// `other` becomes part of `area`.
struct MergeAreas {
    [[nodiscard]] bool operator==(const MergeAreas&) const = default;

    AreaId area{};
    AreaId other{};
};

struct GiveArea {
    [[nodiscard]] bool operator==(const GiveArea&) const = default;

    AreaId area{};
    LandOwner to;
};

struct SetRoad {
    [[nodiscard]] bool operator==(const SetRoad&) const = default;

    AreaId area{};
    bool is_road = false;
};

/// Replaces what they may do there. A grant of nothing takes all of it away.
struct GiveRight {
    [[nodiscard]] bool operator==(const GiveRight&) const = default;

    AreaId area{};
    Subject to;
    Grant grant;
};

struct BanPerson {
    [[nodiscard]] bool operator==(const BanPerson&) const = default;

    AreaId area{};
    PersonId person{};
    Term term;
};

struct UnbanPerson {
    [[nodiscard]] bool operator==(const UnbanPerson&) const = default;

    AreaId area{};
    PersonId person{};
};

/// What someone wants to do with land.
using LandRequest = std::variant<ClaimCity, SplitArea, MergeAreas, GiveArea, SetRoad, GiveRight,
                                 BanPerson, UnbanPerson>;

}  // namespace vw::land
