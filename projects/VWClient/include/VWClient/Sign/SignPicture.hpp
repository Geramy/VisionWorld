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
    /// Four bytes for each pixel: red, green and blue, already multiplied by alpha.
    std::vector<std::uint8_t> pixels;
};

/// Null takes the sign away.
using SignNews = LatestValue<std::shared_ptr<const SignPicture>>;

}  // namespace vw::client
