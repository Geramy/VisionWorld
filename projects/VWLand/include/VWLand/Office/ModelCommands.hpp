#pragma once

#include <VWLand/Models/ModelRules.hpp>
#include <VWLand/Office/Commands.hpp>

namespace vw::land {

/// What people do with files of their own.
class ModelCommands {
public:
    using Result = Commands::Result;

    explicit ModelCommands(const Commands& base) : base_(base) {}

    /// Writes down what somebody imported, whose files are all there. Nothing changes when it
    /// was imported before.
    [[nodiscard]] Result add(const things::ModelFacts& facts, const ModelRules& rules) const;

private:
    Commands base_;
};

}  // namespace vw::land
