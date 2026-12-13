#include <VWShared/Terrain/RiceCode.hpp>

namespace vw {

RiceCode RiceCode::best_for(std::span<const std::uint32_t> values) {
    unsigned best = 0;
    auto fewest = UINT64_MAX;
    for (unsigned k = 0; k <= kMostLowBits; ++k) {
        std::uint64_t bits = values.size() * (k + 1);
        for (const auto value : values) {
            bits += value >> k;
        }
        if (bits >= fewest) {
            break;
        }
        fewest = bits;
        best = k;
    }
    return RiceCode{best};
}

void RiceCode::write(BitWriter& writer, std::uint32_t value) const {
    auto ones = value >> low_bits_;
    for (; ones >= 16; ones -= 16) {
        writer.write(0xFFFF, 16);
    }
    writer.write((1U << ones) - 1, ones + 1);
    writer.write(value, low_bits_);
}

std::optional<RiceCode> RiceCode::read_start(BitReader& reader) {
    const auto low_bits = reader.read(kBitsForStart);
    return low_bits && *low_bits <= kMostLowBits ? std::optional{RiceCode{*low_bits}}
                                                 : std::nullopt;
}

std::optional<std::uint32_t> RiceCode::read(BitReader& reader, std::uint32_t largest) const {
    const auto ones = reader.read_ones();
    const auto rest = reader.read(low_bits_);
    if (!ones || !rest || *ones > (largest >> low_bits_)) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(*ones << low_bits_) | *rest;
}

}  // namespace vw
