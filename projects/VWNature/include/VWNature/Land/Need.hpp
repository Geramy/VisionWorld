#pragma once

#include <cstdint>

namespace vw::nature {

/// How urgently someone needs an area.
enum class Need : std::uint8_t {
    /// Someone stands there or wants to go there.
    Now,
    /// Someone may come there, or looks at it from afar.
    Later
};

}  // namespace vw::nature
