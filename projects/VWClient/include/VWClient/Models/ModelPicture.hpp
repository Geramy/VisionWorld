#pragma once

#include <VWScanCore/Pack/Pixels.hpp>
#include <VWShared/Core/Bytes.hpp>

#import <Metal/Metal.h>

#include <cstddef>

namespace vw::client {

/// Unpacks a picture that came with a model.
struct ModelPicture {
    /// No side is longer than `longest_side`, however large the file says it is. Nil when the
    /// system cannot read it. Its smaller copies are still to be made.
    [[nodiscard]] static id<MTLTexture> read(id<MTLDevice> device, ByteView file, bool is_color,
                                             std::size_t longest_side);
    /// The same for the processor, without points when the system cannot read it. Colours are
    /// times how solid they are.
    [[nodiscard]] static scan::Pixels unpack(ByteView file, bool is_color, std::size_t longest_side);
    /// Gives colours alone instead.
    static void make_plain(scan::Pixels& pixels);
};

}  // namespace vw::client
