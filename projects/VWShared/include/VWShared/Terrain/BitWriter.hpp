#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <cstdint>
#include <utility>

namespace vw {

/// Packs numbers of any number of bits into bytes, the lowest bits first.
class BitWriter {
public:
    /// Writes the lowest `count` bits of `value`, at most 32.
    void write(std::uint32_t value, unsigned count) {
        const auto mask = (std::uint64_t{1} << count) - 1;
        waiting_ |= (value & mask) << waiting_count_;
        waiting_count_ += count;
        while (waiting_count_ >= 8) {
            bytes_.push_back(static_cast<std::byte>(waiting_ & 0xFF));
            waiting_ >>= 8;
            waiting_count_ -= 8;
        }
    }

    /// Everything written, filled up with zeros to a whole byte.
    [[nodiscard]] ByteBuffer take() {
        if (waiting_count_ > 0) {
            write(0, 8 - waiting_count_);
        }
        return std::exchange(bytes_, {});
    }

private:
    ByteBuffer bytes_;
    std::uint64_t waiting_ = 0;
    unsigned waiting_count_ = 0;
};

}  // namespace vw
