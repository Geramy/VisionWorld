#pragma once

#include <chrono>
#include <optional>

namespace vw::land {

/// Real time, as it must mean the same after the server was restarted.
using Time = std::chrono::sys_seconds;

/// How long something holds.
struct Term {
    [[nodiscard]] bool holds_at(Time now) const { return !until || now < *until; }
    [[nodiscard]] bool operator==(const Term&) const = default;

    /// Empty for good.
    std::optional<Time> until;
};

}  // namespace vw::land
