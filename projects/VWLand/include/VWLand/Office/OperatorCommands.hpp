#pragma once

#include <VWLand/Office/Commands.hpp>

#include <optional>

namespace vw::land {

/// What only the operator of the world does. Nobody may ask for it over the network.
class OperatorCommands {
public:
    using Result = Commands::Result;

    explicit OperatorCommands(const Commands& base) : base_(base) {}

    /// Makes a new person for a device that nobody has. Find them with
    /// `People::person_with` once it is stored.
    [[nodiscard]] Result admit(const DeviceKey& device) const;
    /// Gives a person one more device. Whoever calls it must have proof that it is
    /// the same person.
    [[nodiscard]] Result link(const DeviceKey& device, PersonId person) const;
    /// For a device that was lost or stolen.
    [[nodiscard]] Result unlink(const DeviceKey& device) const;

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
