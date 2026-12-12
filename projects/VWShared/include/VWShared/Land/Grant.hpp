#pragma once

#include <VWShared/Land/ActionSet.hpp>
#include <VWShared/Land/Term.hpp>

namespace vw::land {

struct Grant {
    [[nodiscard]] bool covers(Action action, Time now) const {
        return actions.contains(action) && term.holds_at(now);
    }
    [[nodiscard]] bool operator==(const Grant&) const = default;

    ActionSet actions;
    Term term;
};

}  // namespace vw::land
