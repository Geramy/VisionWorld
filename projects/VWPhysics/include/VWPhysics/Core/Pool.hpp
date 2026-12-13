#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::physics {

/// Rows of `kWidth` things in one array. A row keeps its number until it is given back.
template <typename T, std::size_t kWidth = 1>
class Pool {
public:
    static constexpr std::uint32_t kNone = 0xFFFF'FFFF;

    [[nodiscard]] std::uint32_t take() {
        if (!free_.empty()) {
            const auto row = free_.back();
            free_.pop_back();
            for (auto& thing : of(row)) {
                thing = T{};
            }
            return row;
        }
        all_.resize(all_.size() + kWidth);
        return static_cast<std::uint32_t>(all_.size() / kWidth - 1);
    }
    void give_back(std::uint32_t row) { free_.push_back(row); }

    [[nodiscard]] T& operator[](std::uint32_t row) { return all_[row * kWidth]; }
    [[nodiscard]] const T& operator[](std::uint32_t row) const { return all_[row * kWidth]; }
    [[nodiscard]] std::span<T, kWidth> of(std::uint32_t row) {
        return std::span<T, kWidth>{all_.data() + row * kWidth, kWidth};
    }
    [[nodiscard]] std::span<const T, kWidth> of(std::uint32_t row) const {
        return std::span<const T, kWidth>{all_.data() + row * kWidth, kWidth};
    }
    [[nodiscard]] std::span<T> all() { return all_; }

private:
    std::vector<T> all_;
    std::vector<std::uint32_t> free_;
};

}  // namespace vw::physics
