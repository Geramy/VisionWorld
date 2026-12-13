#pragma once

#include <cstdint>

namespace vw::inventory {

/// Values are stored and part of the protocol: never reuse or renumber one.
enum class EntryKind : std::uint8_t {
    Folder = 0,
    Thing = 1,
    Look = 2,
    Clothes = 3,
    Picture = 4,
    Note = 5,
    Place = 6,
    Script = 7,
    Scan = 8,
};

inline constexpr EntryKind kLastEntryKind = EntryKind::Scan;

}  // namespace vw::inventory
