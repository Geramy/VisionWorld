#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Core/Bytes.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// A scanned thing at one level of detail, in metres with y up.
struct ModelLevel {
    std::vector<avatar::Vector3> points;
    /// As many as points.
    std::vector<avatar::Vector3> normals;
    /// As many as points, from the upper left corner of the pictures.
    std::vector<std::array<float, 2>> picture_places;
    /// Three for each triangle.
    std::vector<std::uint32_t> corners;
    /// JPEG or PNG files. Either may be empty.
    ByteBuffer color_picture;
    ByteBuffer normal_picture;
};

}  // namespace vw::scan
