#pragma once

#include <cstddef>
#include <cstring>
#include <span>
#include <vector>

namespace vw::client {

/// Takes one thing after another and remembers when there was not enough.
class ByteReader {
public:
    explicit ByteReader(std::span<const std::byte> bytes) : left_(bytes) {}

    template <typename T>
    T take() {
        T value{};
        take_into(&value, 1);
        return value;
    }
    template <typename T>
    std::vector<T> take_many(std::size_t count) {
        if (count > left_.size() / sizeof(T)) {
            is_good_ = false;
            return {};
        }
        std::vector<T> values(count);
        take_into(values.data(), count);
        return values;
    }
    [[nodiscard]] bool is_finished() const { return is_good_ && left_.empty(); }
    [[nodiscard]] bool is_good() const { return is_good_; }

private:
    template <typename T>
    void take_into(T* target, std::size_t count) {
        const auto size = count * sizeof(T);
        if (size > left_.size()) {
            is_good_ = false;
        } else if (size > 0) {
            std::memcpy(target, left_.data(), size);
            left_ = left_.subspan(size);
        }
    }

    std::span<const std::byte> left_;
    bool is_good_ = true;
};

}  // namespace vw::client
