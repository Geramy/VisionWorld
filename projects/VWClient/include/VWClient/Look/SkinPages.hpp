#pragma once

#include <VWShared/Core/Bytes.hpp>

namespace vw::client {

/// The pictures of a painted skin as PageBlocks packs them, in the cuts of SkinLayout. They hold
/// nothing but skin, so they fit everybody in all clothes. See avatar::SkinFile.
struct SkinPages {
    ByteBuffer face;
    ByteBuffer head;
    ByteBuffer body;
    /// 2048 x 2048 alone. Both or none.
    ByteBuffer fine_face;
    ByteBuffer fine_body;
};

}  // namespace vw::client
