#pragma once

#include <VWNature/Planet/BitPacker.hpp>
#include <VWNature/Planet/BitUnpacker.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

namespace vw::nature {

/// Whole numbers that are mostly near 0, above or below it. First comes how many digits one
/// has, which is learned for each kind of surroundings, then the digits.
class NumberCode {
public:
    static constexpr std::size_t kKinds = 64;

    void write(BitPacker& packer, std::int32_t number, std::size_t kind) {
        const auto folded = fold(number);
        const auto digits = static_cast<std::uint32_t>(std::bit_width(folded));
        std::uint32_t node = 1;
        for (auto bit = kLengthBits - 1; bit >= 0; --bit) {
            const auto is_set = (digits >> bit & 1U) != 0;
            packer.write(is_set, lengths_[kind][node]);
            node = node << 1 | (is_set ? 1U : 0U);
        }
        if (digits > 1) {
            packer.write((folded >> (digits - 2) & 1U) != 0, seconds_[digits]);
            packer.write_plain(folded & ((1U << (digits - 2)) - 1U), static_cast<int>(digits) - 2);
        }
    }

    [[nodiscard]] std::int32_t read(BitUnpacker& unpacker, std::size_t kind) {
        std::uint32_t node = 1;
        for (auto bit = 0; bit < kLengthBits; ++bit) {
            node = node << 1 | (unpacker.read(lengths_[kind][node]) ? 1U : 0U);
        }
        const auto digits = node - (1U << kLengthBits);
        auto folded = digits == 0 ? 0U : 1U;
        if (digits > 1) {
            folded = folded << 1 | (unpacker.read(seconds_[digits]) ? 1U : 0U);
            folded = folded << (digits - 2) | unpacker.read_plain(static_cast<int>(digits) - 2);
        }
        return unfold(folded);
    }

private:
    static constexpr int kLengthBits = 5;

    /// 0, -1, 1, -2, 2 and so on become 0, 1, 2, 3, 4.
    static std::uint32_t fold(std::int32_t number) {
        return static_cast<std::uint32_t>(number) << 1 ^ static_cast<std::uint32_t>(number >> 31);
    }
    static std::int32_t unfold(std::uint32_t folded) {
        return static_cast<std::int32_t>(folded >> 1 ^ (0U - (folded & 1U)));
    }

    std::array<std::array<BitChance, std::size_t{1} << kLengthBits>, kKinds> lengths_{};
    std::array<BitChance, std::size_t{1} << kLengthBits> seconds_{};
};

}  // namespace vw::nature
