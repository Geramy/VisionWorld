#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Terrain/WaterSheet.hpp>

#include <cstddef>
#include <optional>

namespace vw {

/// Squeezes a sheet of water into few bytes without losing anything. Most of a sheet is
/// dry, so it first says how far each stretch with and without water goes.
class WaterCodec {
public:
    [[nodiscard]] static ByteBuffer pack(const WaterSheet& water);

    /// Empty when `bytes` are not what pack() writes for a sheet of that side.
    [[nodiscard]] static std::optional<WaterSheet> unpack(ByteView bytes, std::size_t side);
};

}  // namespace vw
