#pragma once

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

namespace vw::client {

/// One eye's colour and depth, copied out of the GPU.
struct FramePicture {
    /// Writes `name`-color.png and `name`-depth.png, and logs what they hold. In
    /// the depth picture near is bright, and red has depth 0. `name`-drawn.png is the
    /// colour before the uneven pixel sizes are undone, and `name`-gaze.png has a shade for
    /// each of the GazeAreas.
    void save(NSString* name) const;

    id<MTLBuffer> color;
    id<MTLBuffer> depth;
    NSUInteger row_bytes;
    NSUInteger width;
    NSUInteger height;
    /// A headset draws fewer pixels where the player does not look. Nil when all
    /// pixels are the same size.
    id<MTLRasterizationRateMap> rates;
    NSUInteger rate_layer;
    /// Nil when there are no GazeAreas.
    id<MTLBuffer> gaze;
    NSUInteger gaze_row_bytes;
    NSUInteger gaze_pixel_bytes;
};

}  // namespace vw::client
