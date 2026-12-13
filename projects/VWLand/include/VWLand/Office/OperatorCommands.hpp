#pragma once

#include <VWLand/Office/Commands.hpp>
#include <VWLand/People/Arrival.hpp>

#include <optional>

namespace vw::land {

/// What only the operator of the world does. Nobody may ask for it over the network.
class OperatorCommands {
public:
    using Result = Commands::Result;

    explicit OperatorCommands(const Commands& base) : base_(base) {}

    /// Someone arrives. `People::person_with` then knows them,
    /// for a new person once it is stored. Ask `AdmissionRules::is_worth_noting` first.
    [[nodiscard]] Result admit(const Arrival& arrival) const;
    /// For someone whose key was stolen or lost.
    [[nodiscard]] Result replace_key(PersonId person, const PersonKey& key) const;

    [[nodiscard]] Result enrol(PersonId person) const;
    [[nodiscard]] Result suspend(PersonId person, const std::optional<Term>& term) const;

    /// All that they put on land, until it is shown again.
    [[nodiscard]] Result hide_things(PersonId person, bool is_hidden) const;
    /// Sends it home to its owner.
    [[nodiscard]] Result take_thing(ThingId id) const;
    /// Removes everything that looks like this, for good. Nobody can import it again.
    [[nodiscard]] Result take_model(const ImportedModel::Key& file) const;
    /// Those of them that no thing has meanwhile.
    [[nodiscard]] Result forget_models(const std::vector<ImportedModel::Key>& files) const;

    /// Also ends the groups that only they were in, and leaves the land of all of
    /// them without an owner.
    [[nodiscard]] Result remove(PersonId person) const;

private:
    [[nodiscard]] Result done(Outcome<PeopleChanges> outcome, Deed deed, PersonId person) const;

    Commands base_;
};

}  // namespace vw::land
