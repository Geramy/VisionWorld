#include <VWNature/Planet/BitUnpacker.hpp>

namespace vw::nature {
namespace {

constexpr std::uint32_t kLeastRange = 1U << 24;

}  // namespace

BitUnpacker::BitUnpacker(std::span<const std::byte> bytes) : bytes_(bytes) {
    for (auto i = 0; i < 5; ++i) {
        code_ = code_ << 8 | next();
    }
}

bool BitUnpacker::read(BitChance& chance) {
    const auto border = (range_ >> BitChance::kBits) * chance.zero;
    const auto bit = code_ >= border;
    if (bit) {
        code_ -= border;
        range_ -= border;
    } else {
        range_ = border;
    }
    chance.learn(bit);
    while (range_ < kLeastRange) {
        range_ <<= 8;
        code_ = code_ << 8 | next();
    }
    return bit;
}

std::uint32_t BitUnpacker::read_plain(int bits) {
    std::uint32_t value = 0;
    for (auto i = 0; i < bits; ++i) {
        range_ >>= 1;
        const auto bit = code_ >= range_;
        code_ -= bit ? range_ : 0;
        value = value << 1 | (bit ? 1U : 0U);
        while (range_ < kLeastRange) {
            range_ <<= 8;
            code_ = code_ << 8 | next();
        }
    }
    return value;
}

std::uint32_t BitUnpacker::next() {
    if (bytes_.empty()) {
        return 0;
    }
    const auto byte = static_cast<std::uint32_t>(bytes_.front());
    bytes_ = bytes_.subspan(1);
    return byte;
}

}  // namespace vw::nature
