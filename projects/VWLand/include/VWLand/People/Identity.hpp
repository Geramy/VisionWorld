#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/PersonKey.hpp>

namespace vw::land {

/// The key by which we know a person again. The id is never made from it, so a person
/// whose key was stolen can get another one and keeps everything.
struct Identity {
    using Key = PersonKey;

    [[nodiscard]] const PersonKey& key() const { return proof; }
    [[nodiscard]] bool operator==(const Identity&) const = default;

    PersonKey proof;
    PersonId person{};
};

}  // namespace vw::land
