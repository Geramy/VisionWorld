#include <VWShared/Packets/Terrain/PackedLand.hpp>

#include <VWShared/Terrain/HeightCodec.hpp>
#include <VWShared/Terrain/WaterCodec.hpp>

#include <utility>

namespace vw::packets {
namespace {

ByteBuffer copied(const PackedLand::WireBytes* bytes) {
    if (bytes == nullptr) {
        return {};
    }
    const auto view = std::as_bytes(std::span{bytes->data(), bytes->size()});
    return {view.begin(), view.end()};
}

flatbuffers::Offset<PackedLand::WireBytes> written(flatbuffers::FlatBufferBuilder& builder,
                                                   const ByteBuffer& bytes) {
    return builder.CreateVector(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

}  // namespace

PackedLand::PackedLand(std::span<const std::int32_t> heights, const WaterSheet* water)
    : bytes_(std::make_shared<const Bytes>(
          Bytes{HeightCodec::pack(heights),
                water != nullptr ? WaterCodec::pack(*water) : ByteBuffer{}})) {}

PackedLand::PackedLand(const WireBytes& heights, const WireBytes* water)
    : bytes_(std::make_shared<const Bytes>(Bytes{copied(&heights), copied(water)})) {}

std::optional<PackedLand::Land> PackedLand::unpack(std::size_t water_side) const {
    auto heights = bytes_ ? HeightCodec::unpack(bytes_->heights) : std::nullopt;
    if (!heights) {
        return std::nullopt;
    }
    Land land{std::move(*heights), nullptr};
    if (!bytes_->water.empty()) {
        auto water = WaterCodec::unpack(bytes_->water, water_side);
        if (!water) {
            return std::nullopt;
        }
        land.water = std::make_shared<const WaterSheet>(std::move(*water));
    }
    return land;
}

flatbuffers::Offset<PackedLand::WireBytes> PackedLand::write_heights(
    flatbuffers::FlatBufferBuilder& builder) const {
    return bytes_ ? written(builder, bytes_->heights) : flatbuffers::Offset<WireBytes>{};
}

flatbuffers::Offset<PackedLand::WireBytes> PackedLand::write_water(
    flatbuffers::FlatBufferBuilder& builder) const {
    return bytes_ && !bytes_->water.empty() ? written(builder, bytes_->water)
                                            : flatbuffers::Offset<WireBytes>{};
}

}  // namespace vw::packets
