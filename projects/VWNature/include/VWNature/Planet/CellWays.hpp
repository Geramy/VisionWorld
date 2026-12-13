#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// For each cell the one beside it that its water goes to, or the cell itself. Cells are
/// counted ring by ring, so no way is longer than two rings have cells.
class CellWays {
public:
    /// With more, a way does not fit.
    static constexpr std::uint32_t kMostInTwoRings = 32'767;

    explicit CellWays(std::uint32_t cells) : steps_(cells) {}

    [[nodiscard]] std::uint32_t operator[](std::uint32_t cell) const {
        return static_cast<std::uint32_t>(static_cast<std::int64_t>(cell) + steps_[cell]);
    }
    void set(std::uint32_t cell, std::uint32_t below) {
        steps_[cell] = static_cast<std::int16_t>(static_cast<std::int64_t>(below) - static_cast<std::int64_t>(cell));
    }

private:
    std::vector<std::int16_t> steps_;
};

}  // namespace vw::nature
