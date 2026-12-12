#pragma once

#include <VWLand/Office/Commands.hpp>

#include <optional>

namespace vw::land {

/// What only the operator of the world does. Nobody may ask for it over the network.
class OperatorCommands {
public:
    using Result = Commands::Result;

    explicit OperatorCommands(const Commands& base) : base_(base) {}

    /// Someone arrives and has proven both keys. `People::person_with` then knows them,
    /// for a new person once it is stored. Ask `AdmissionRules::is_worth_noting` first.
    [[nodiscard]] Result admit(const PersonKey& key, const DeviceKey& device) const;
    /// For someone whose key was stolen or lost.
    [[nodiscard]] Result replace_key(PersonId person, const PersonKey& key) const;

    [[nodiscard]] Result enrol(PersonId person) const;
    [[nodiscard]] Result suspend(PersonId person, const std::optional<Term>& term) const;

    /// Also ends the groups that only they were in, and leaves the land of all of
    /// them without an owner.
    [[nodiscard]] Result remove(PersonId person) const;

private:
    [[nodiscard]] Result done(Outcome<PeopleChanges> outcome, Deed deed, PersonId person) const;

    Commands base_;
};

}  // namespace vw::land
