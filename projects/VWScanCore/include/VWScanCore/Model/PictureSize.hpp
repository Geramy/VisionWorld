#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <cstdint>
#include <optional>

namespace vw::scan {

struct PictureSize {
    std::uint32_t width = 0;
    std::uint32_t height = 0;

    friend constexpr bool operator==(const PictureSize&, const PictureSize&) = default;
};

/// What the head of a JPEG or PNG file says, without unpacking the picture. Nothing for other
/// files and for damaged heads.
[[nodiscard]] std::optional<PictureSize> picture_size(ByteView file);

}  // namespace vw::scan
