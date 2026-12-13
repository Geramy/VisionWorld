#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Land/Term.hpp>
#include <VWShared/Things/ModelFacts.hpp>

#include <cstdint>
#include <vector>

namespace vw::land {

/// A file that somebody imported, which everyone may see in the world.
struct ImportedModel {
    using Key = Sha256::Digest;

    [[nodiscard]] const Key& key() const { return form.file; }
    [[nodiscard]] bool operator==(const ImportedModel&) const = default;

    things::ModelForm form{};
    std::vector<things::ModelPage> pages{};
    std::uint32_t materials = 0;
    things::ModelKind kind = things::ModelKind::Thing;
    /// Of those files that were not there yet when it came.
    std::uint64_t new_bytes = 0;
    /// What it cost the world to take it, see ModelWeights.
    std::uint64_t weight = 0;
    /// The first who did. Nobody when they are no more.
    PersonId importer{};
    Time imported_at{};
    /// It stays written down, so that nobody can import it again.
    bool is_taken_away = false;
};

}  // namespace vw::land
