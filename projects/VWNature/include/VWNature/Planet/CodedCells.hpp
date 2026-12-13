#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace vw::nature {

/// A number for each cell of the planet, where many cells have the same one: each cell keeps
/// only which. Gives exactly the numbers that were put in.
template <typename Code>
class CodedCells {
public:
    /// A cell with the code 2 has the third of `numbers`.
    CodedCells(std::vector<Code> codes, std::vector<float> numbers)
        : codes_(std::move(codes)), numbers_(std::move(numbers)) {}

    [[nodiscard]] float operator[](std::uint32_t cell) const { return numbers_[codes_[cell]]; }
    [[nodiscard]] std::size_t size() const { return codes_.size(); }
    [[nodiscard]] Code code(std::uint32_t cell) const { return codes_[cell]; }
    [[nodiscard]] const std::vector<float>& numbers() const { return numbers_; }

private:
    std::vector<Code> codes_;
    std::vector<float> numbers_;
};

}  // namespace vw::nature
