#pragma once

#include <cstddef>
#include <optional>

namespace vw::client {

/// Hands out parts of a piece of memory, one behind the other, until all of it is free again.
class MemoryParts {
public:
    /// Each part begins at a multiple of this, which is enough for everything that a graphics
    /// chip reads.
    static constexpr std::size_t kStep = 256;

    explicit MemoryParts(std::size_t bytes = 0) : bytes_(bytes) {}

    /// Where the part begins. Empty when there is no room left for it.
    [[nodiscard]] std::optional<std::size_t> take(std::size_t bytes) {
        if (bytes > bytes_ || next_ > bytes_ - bytes) {
            return std::nullopt;
        }
        const auto first = next_;
        next_ += (bytes + kStep - 1) / kStep * kStep;
        return first;
    }
    void free_all() { next_ = 0; }

    [[nodiscard]] std::size_t bytes() const { return bytes_; }

private:
    std::size_t bytes_;
    std::size_t next_ = 0;
};

}  // namespace vw::client
