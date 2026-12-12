#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vw::client {

/// Decides which of the people that came with the app a player looks like, until players
/// choose for themselves. Everybody sees the same, whatever order the people are in. When
/// one joins the cast, some players become that one and nobody else changes.
class Cast {
public:
    void add(std::string_view name);

    /// Counts in the order of add(). Somebody must have been added.
    [[nodiscard]] std::size_t pick(PlayerId player) const;

private:
    std::vector<std::uint64_t> names_;
};

}  // namespace vw::client
