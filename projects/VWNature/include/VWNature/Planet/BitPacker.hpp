#pragma once

#include <VWNature/Planet/BitChance.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// Writes bits so that those that were to be expected take little room (a range coder, as
/// in LZMA). BitUnpacker reads them back.
class BitPacker {
public:
    /// The chance learns from the bit.
    void write(bool bit, BitChance& chance);
    /// Bits that nobody can expect, the highest first.
    void write_plain(std::uint32_t value, int bits);

    /// What was written. Nothing can be added any more.
    [[nodiscard]] std::vector<std::byte> finish();

private:
    void shift();

    std::vector<std::byte> bytes_;
    std::uint64_t low_ = 0;
    std::uint32_t range_ = 0xFFFF'FFFFU;
    /// Bytes that a carry could still change: one, and then only full ones.
    std::uint64_t waiting_ = 1;
    std::uint8_t first_waiting_ = 0;
};

}  // namespace vw::nature
