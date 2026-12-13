#pragma once

#include <VWClientCore/Threads/LatestValue.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace vw::client {

/// What a sign in the world shows.
struct SignPicture {
    std::size_t width = 0;
    std::size_t height = 0;
    float metres_wide = 0.0F;
    /// How many copies there are, each half as wide and high as the one before. A headset
    /// draws few pixels towards the edge of the view, and letters get ragged without them.
    std::size_t sizes = 1;
    /// Four bytes for each pixel: red, green and blue, already multiplied by alpha. The
    /// smaller copies follow after the picture.
    std::vector<std::uint8_t> pixels;
};

/// Null takes the sign away.
using SignNews = LatestValue<std::shared_ptr<const SignPicture>>;

}  // namespace vw::client
