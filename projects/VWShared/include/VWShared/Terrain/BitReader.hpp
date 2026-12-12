#pragma once

#include <VWShared/Core/Bytes.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw {

/// Reads what a BitWriter wrote.
class BitReader {
public:
    explicit BitReader(ByteView bytes) : bytes_(bytes) {}

    /// The next `count` bits, at most 32. Empty when there are not so many left.
    [[nodiscard]] std::optional<std::uint32_t> read(unsigned count) {
        if (waiting_count_ < count) {
            refill();
        }
        if (waiting_count_ < count) {
            return std::nullopt;
        }
        const auto value = waiting_ & ((std::uint64_t{1} << count) - 1);
        skip(count);
        return static_cast<std::uint32_t>(value);
    }

    /// How many ones come before the next zero. Takes the zero too. Empty when the
    /// bytes end first.
    [[nodiscard]] std::optional<std::size_t> read_ones() {
        std::size_t ones = 0;
        while (true) {
            refill();
            const auto run = static_cast<unsigned>(std::countr_one(waiting_));
            ones += run;
            if (run < waiting_count_) {
                skip(run + 1);
                return ones;
            }
            if (waiting_count_ == 0) {
                return std::nullopt;
            }
            skip(run);
        }
    }

    /// True when nothing but the zeros of the last byte is left.
    [[nodiscard]] bool is_finished() const {
        return taken_ == bytes_.size() && waiting_count_ < 8 && waiting_ == 0;
    }

private:
    /// Never fills the number, so that what lies above the waiting bits is zero.
    void refill() {
        while (waiting_count_ < 56 && taken_ < bytes_.size()) {
            waiting_ |= std::to_integer<std::uint64_t>(bytes_[taken_++]) << waiting_count_;
            waiting_count_ += 8;
        }
    }

    void skip(unsigned count) {
        waiting_ >>= count;
        waiting_count_ -= count;
    }

    ByteView bytes_;
    std::size_t taken_ = 0;
    std::uint64_t waiting_ = 0;
    unsigned waiting_count_ = 0;
};

}  // namespace vw
