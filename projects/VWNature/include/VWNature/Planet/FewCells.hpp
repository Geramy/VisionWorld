#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// A value for each cell of the planet, where most cells have the same one: only the others
/// take room. Finds each of them at once.
template <typename Value>
class FewCells {
public:
    /// `value_of(cell)` is called once for each of the `cells`, in order.
    template <typename ValueOf>
    FewCells(std::uint32_t cells, Value usual, const ValueOf& value_of) : usual_(usual), blocks_(cells / kCells + 1) {
        for (std::uint32_t cell = 0; cell < cells; ++cell) {
            auto& block = blocks_[cell / kCells];
            if (cell % kCells == 0) {
                block.before = static_cast<std::uint32_t>(others_.size());
            }
            if (const Value value = value_of(cell); value != usual) {
                block.are_others |= std::uint64_t{1} << cell % kCells;
                others_.push_back(value);
            }
        }
        others_.shrink_to_fit();
    }

    [[nodiscard]] Value operator[](std::uint32_t cell) const {
        const auto& block = blocks_[cell / kCells];
        const auto from_here = block.are_others >> cell % kCells;
        if ((from_here & 1U) == 0) {
            return usual_;
        }
        const auto in_block = std::popcount(block.are_others) - std::popcount(from_here);
        return others_[block.before + static_cast<std::size_t>(in_block)];
    }

private:
    static constexpr std::uint32_t kCells = 64;

    struct Block {
        /// A bit for each cell.
        std::uint64_t are_others = 0;
        /// How many there are in the blocks before this one.
        std::uint32_t before = 0;
    };

    Value usual_;
    std::vector<Block> blocks_;
    std::vector<Value> others_;
};

}  // namespace vw::nature
