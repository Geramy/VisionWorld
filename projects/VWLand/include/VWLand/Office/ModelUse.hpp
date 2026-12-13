#pragma once

#include <VWLand/Office/LandBooks.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <optional>
#include <set>
#include <vector>

namespace vw::land {

/// Who sees which model, and which of them are used at all.
class ModelUse {
public:
    explicit ModelUse(const LandBooks& books) : books_(books) {}

    /// Why nobody can have or place this.
    [[nodiscard]] std::optional<Refusal> objection_to(const things::ModelForm& model) const;

    /// The thing as `viewer` may see it. What somebody imported is a plain box for those who
    /// blocked them, and for everyone when their things are hidden.
    [[nodiscard]] things::Thing seen_by(PersonId viewer, const PlacedThing& placed) const;

    /// Those that no thing has, and that came before `since` or whose importer is no more.
    [[nodiscard]] std::vector<things::ModelForm> without_things(Time since) const;

    /// The files of all models that are there.
    [[nodiscard]] std::set<Sha256::Digest> files() const;

private:
    [[nodiscard]] std::set<Sha256::Digest> with_things() const;

    const LandBooks& books_;
};

}  // namespace vw::land
