#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>

namespace vw::client {

/// Takes a color from a screen, 0xRRGGBB, to amounts of light and back.
struct Tone {
    static avatar::Vector3 to_light(std::uint32_t color);
    static std::uint32_t to_color(const avatar::Vector3& light);
};

}  // namespace vw::client
