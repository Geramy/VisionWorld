#pragma once

#import <Foundation/Foundation.h>

#include <cstdint>
#include <vector>

namespace vw::client {

/// A picture in the app's Documents folder.
struct PictureFile {
    /// Blue, green, red and an unused byte, as the drawable stores it.
    using Pixel = std::uint32_t;

    /// Writes `name`.png and logs where.
    static void write(const std::vector<Pixel>& pixels, NSUInteger width, NSUInteger height,
                      NSString* name);
};

}  // namespace vw::client
