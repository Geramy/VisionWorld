#pragma once

#include <VWScanCore/Model/ModelLevel.hpp>

#include <cstddef>
#include <string_view>

namespace vw::scan {

inline ByteBuffer bytes_of(std::string_view text) {
    const auto view = std::as_bytes(std::span{text});
    return {view.begin(), view.end()};
}

/// The head of a PNG file; nothing that could be shown.
inline ByteBuffer png_head(unsigned char width_high = 0) {
    ByteBuffer head = bytes_of(std::string_view{"\x89PNG\r\n\x1A\n\0\0\0\x0DIHDR\0\0\0\x40\0\0\0\x20", 24});
    head[18] = std::byte{width_high};
    return head;
}

inline ModelLevel small_triangle() {
    ModelLevel level;
    level.points = {{0.0F, 0.0F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};
    level.normals.assign(3, {0.0F, 0.0F, 1.0F});
    level.picture_places = {{0.0F, 1.0F}, {1.0F, 1.0F}, {0.0F, 0.0F}};
    level.corners = {0, 1, 2};
    level.color_picture = png_head();
    return level;
}

}  // namespace vw::scan
