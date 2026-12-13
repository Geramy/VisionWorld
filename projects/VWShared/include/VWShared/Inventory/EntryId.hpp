#pragma once

#include <cstdint>

namespace vw::inventory {

/// A folder or item among the belongings of one person. Others have the same numbers for
/// things of their own. Never used again, also when the entry is gone.
enum class EntryId : std::uint64_t {};

/// What everything lies in.
inline constexpr EntryId kTop{0};

}  // namespace vw::inventory
