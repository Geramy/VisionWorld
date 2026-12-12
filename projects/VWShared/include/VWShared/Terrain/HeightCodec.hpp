#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw {

/// Squeezes the heights of a chunk into few bytes without losing any. Land is
/// smooth, so each height is guessed from its neighbours and only the error is
/// written, with the Rice code that suits its row best.
class HeightCodec {
public:
    /// `heights` as TerrainChunk keeps them.
    [[nodiscard]] static ByteBuffer pack(std::span<const std::int32_t> heights);

    /// Empty when `bytes` are not what pack() writes for one whole chunk.
    [[nodiscard]] static std::optional<std::vector<std::int32_t>> unpack(ByteView bytes);
};

}  // namespace vw
