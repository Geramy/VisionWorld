#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Terrain/WaterSheet.hpp>

#include <flatbuffers/flatbuffers.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace vw::packets {

/// The heights of a piece of land and its water, as they travel. Copies share the bytes,
/// so land is packed once, however many players it goes to.
class PackedLand {
public:
    using WireBytes = flatbuffers::Vector<std::uint8_t>;

    struct Land {
        std::vector<std::int32_t> heights;
        /// Null when there is none but the sea.
        std::shared_ptr<const WaterSheet> water;
    };

    /// For packets without land.
    PackedLand() = default;
    /// `water` may be null.
    PackedLand(std::span<const std::int32_t> heights, const WaterSheet* water);
    /// From a packet. `water` may be null.
    PackedLand(const WireBytes& heights, const WireBytes* water);

    /// Empty when the bytes are no land with `water_side` levels of water along a side.
    [[nodiscard]] std::optional<Land> unpack(std::size_t water_side) const;

    [[nodiscard]] std::size_t size() const {
        return bytes_ ? bytes_->heights.size() + bytes_->water.size() : 0;
    }

    /// Both are null when there is nothing to write.
    [[nodiscard]] flatbuffers::Offset<WireBytes> write_heights(flatbuffers::FlatBufferBuilder& builder) const;
    [[nodiscard]] flatbuffers::Offset<WireBytes> write_water(flatbuffers::FlatBufferBuilder& builder) const;

private:
    struct Bytes {
        ByteBuffer heights;
        /// Empty when there is none.
        ByteBuffer water;
    };

    std::shared_ptr<const Bytes> bytes_;
};

}  // namespace vw::packets
