#pragma once

#include <cstddef>
#include <vector>

namespace vw::server {

/// A square of values, row after row from the lowest z.
template <typename Value>
class Grid {
public:
    Grid() = default;
    explicit Grid(std::size_t side, Value value = {}) : side_(side), values_(side * side, value) {}

    [[nodiscard]] std::size_t side() const { return side_; }
    [[nodiscard]] std::size_t size() const { return values_.size(); }

    [[nodiscard]] std::size_t index(std::size_t x, std::size_t z) const { return z * side_ + x; }

    [[nodiscard]] Value& operator[](std::size_t index) { return values_[index]; }
    [[nodiscard]] const Value& operator[](std::size_t index) const { return values_[index]; }

private:
    std::size_t side_ = 0;
    std::vector<Value> values_;
};

}  // namespace vw::server
