#pragma once

#include <VWClientCore/Options/Option.hpp>

#include <string_view>
#include <utility>
#include <vector>

namespace vw::client {

/// All that can be done, by ability. Each part of the game adds its own options.
class OptionList {
public:
    void add(Ability ability, Option option) {
        options_.emplace_back(ability, std::move(option));
    }

    /// What can be done with `target`, the main thing first and what only owners do
    /// last. Within each, as they were added. An option that several abilities bring
    /// comes once.
    [[nodiscard]] std::vector<Option> for_target(const Target& target) const;

    /// Does nothing, and returns false, when the option no longer applies.
    bool act(std::string_view id, const Target& target) const;

private:
    std::vector<std::pair<Ability, Option>> options_;
};

}  // namespace vw::client
