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

    /// Why nobody can wear this skin.
    [[nodiscard]] std::optional<Refusal> objection_to_skin(const Sha256::Digest& skin) const;
    /// How everyone sees a person. A painted skin that is hidden or taken away is left out.
    /// Empty for someone who has not chosen.
    [[nodiscard]] std::optional<avatar::AvatarLook> look_of(PersonId person) const;

    /// The thing as `viewer` may see it. What somebody imported is a plain box for those who
    /// blocked them, and for everyone when their things are hidden.
    [[nodiscard]] things::Thing seen_by(PersonId viewer, const PlacedThing& placed) const;

    /// Those that no thing has and nobody wears, and that came before `since` or whose importer is no more.
    [[nodiscard]] std::vector<things::ModelForm> unused(Time since) const;

    /// The files of all models that are there.
    [[nodiscard]] std::set<Sha256::Digest> files() const;

private:
    [[nodiscard]] std::set<Sha256::Digest> used() const;
    [[nodiscard]] bool is_hidden(PersonId person) const;

    const LandBooks& books_;
};

}  // namespace vw::land
