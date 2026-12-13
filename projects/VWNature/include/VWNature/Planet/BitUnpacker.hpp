#pragma once

#include <VWNature/Planet/BitChance.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace vw::nature {

/// Reads what BitPacker wrote, with chances that started the same. Gives zeros beyond the
/// end, so whoever reads must know how much there is.
class BitUnpacker {
public:
    /// The bytes must outlive this.
    explicit BitUnpacker(std::span<const std::byte> bytes);

    [[nodiscard]] bool read(BitChance& chance);
    [[nodiscard]] std::uint32_t read_plain(int bits);

private:
    std::uint32_t next();

    std::span<const std::byte> bytes_;
    std::uint32_t range_ = 0xFFFF'FFFFU;
    std::uint32_t code_ = 0;
};

}  // namespace vw::nature
