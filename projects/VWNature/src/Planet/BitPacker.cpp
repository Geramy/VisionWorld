#include <VWNature/Planet/BitPacker.hpp>

#include <utility>

namespace vw::nature {
namespace {

constexpr std::uint32_t kLeastRange = 1U << 24;

}  // namespace

void BitPacker::write(bool bit, BitChance& chance) {
    const auto border = (range_ >> BitChance::kBits) * chance.zero;
    if (bit) {
        low_ += border;
        range_ -= border;
    } else {
        range_ = border;
    }
    chance.learn(bit);
    while (range_ < kLeastRange) {
        range_ <<= 8;
        shift();
    }
}

void BitPacker::write_plain(std::uint32_t value, int bits) {
    for (auto bit = bits - 1; bit >= 0; --bit) {
        range_ >>= 1;
        low_ += (value >> bit & 1U) != 0 ? range_ : 0;
        while (range_ < kLeastRange) {
            range_ <<= 8;
            shift();
        }
    }
}

std::vector<std::byte> BitPacker::finish() {
    for (auto i = 0; i < 5; ++i) {
        shift();
    }
    return std::move(bytes_);
}

void BitPacker::shift() {
    const auto carry = static_cast<std::uint8_t>(low_ >> 32);
    if (low_ < 0xFF00'0000U || carry != 0) {
        for (; waiting_ > 0; --waiting_) {
            bytes_.push_back(static_cast<std::byte>(first_waiting_ + carry));
            first_waiting_ = 0xFF;
        }
        first_waiting_ = static_cast<std::uint8_t>(low_ >> 24);
    }
    ++waiting_;
    low_ = (low_ & 0x00FF'FFFFU) << 8;
}

}  // namespace vw::nature
