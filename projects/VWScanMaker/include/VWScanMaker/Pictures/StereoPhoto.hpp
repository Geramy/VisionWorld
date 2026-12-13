#pragma once

#import <Foundation/Foundation.h>

#include <cstddef>
#include <optional>

namespace vw::scan {

/// Where the two pictures are in a spatial photo, and how far apart the lenses were.
struct StereoPhoto {
    std::size_t left = 0;
    std::size_t right = 0;
    float lens_distance = 0.0F;
    /// In pixels. 0 when the file does not say.
    float focal_length = 0.0F;
};

/// Nothing for photos with one picture.
[[nodiscard]] std::optional<StereoPhoto> read_stereo_photo(NSURL* file);

/// Writes one of the pictures into a file of its own.
[[nodiscard]] bool write_one_picture(NSURL* photo, std::size_t index, float focal_length, NSURL* to);

}  // namespace vw::scan
