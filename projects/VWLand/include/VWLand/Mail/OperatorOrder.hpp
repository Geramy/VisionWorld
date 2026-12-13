#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Land/Term.hpp>

#include <cstdint>
#include <optional>
#include <variant>

namespace vw::land {

struct SuspendPerson {
    [[nodiscard]] bool operator==(const SuspendPerson&) const = default;

    PersonId person{};
    /// Empty when they may come in again.
    std::optional<Term> term;
};

/// Hides all that a person put on land, or shows it again.
struct HideThings {
    [[nodiscard]] bool operator==(const HideThings&) const = default;

    PersonId person{};
    bool is_hidden = true;
};

struct TakeThing {
    [[nodiscard]] bool operator==(const TakeThing&) const = default;

    ThingId thing{};
};

/// Takes what somebody imported, and all that looks like it, out of the world for good.
struct TakeModel {
    [[nodiscard]] bool operator==(const TakeModel&) const = default;

    Sha256::Digest file{};
};

/// What those who run the world decided, until the server has done it.
struct OperatorOrder {
    [[nodiscard]] bool operator==(const OperatorOrder&) const = default;

    std::int64_t id = 0;
    std::variant<SuspendPerson, HideThings, TakeThing, TakeModel> what;
};

}  // namespace vw::land
