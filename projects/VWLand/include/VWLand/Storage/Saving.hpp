#pragma once

#include <cstdint>

namespace vw::land {

/// How an attempt to store a change went.
enum class Saving : std::uint8_t {
    /// It is durable.
    Saved,
    /// Nobody answers. Try the same change again: it may have been kept.
    Unreachable,
    /// Another server changed the same thing first. Nothing was kept.
    Overtaken,
    /// It will never work. Nothing was kept.
    Impossible,
};

}  // namespace vw::land
