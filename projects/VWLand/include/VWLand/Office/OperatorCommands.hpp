#pragma once

#include <VWLand/Office/Commands.hpp>

#include <optional>

namespace vw::land {

/// What only the operator of the world does. Nobody may ask for it over the network.
class OperatorCommands {
public:
    using Result = Commands::Result;

    explicit OperatorCommands(const Commands& base) : base_(base) {}

    [[nodiscard]] Result enrol(PersonId person) const;
    [[nodiscard]] Result suspend(PersonId person, const std::optional<Term>& term) const;

    /// Also ends the groups that only they were in, and leaves the land of all of
    /// them without an owner.
    [[nodiscard]] Result remove(PersonId person) const;

private:
    Commands base_;
};

}  // namespace vw::land
