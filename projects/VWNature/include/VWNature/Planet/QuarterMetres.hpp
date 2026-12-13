#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// Metres for each cell, none below 0. A plan has heights in whole quarters of a metre, so
/// nothing is lost between two of them.
class QuarterMetres {
public:
    explicit QuarterMetres(std::uint32_t cells) : quarters_(cells) {}

    [[nodiscard]] float operator[](std::uint32_t cell) const { return static_cast<float>(quarters_[cell]) * 0.25F; }
    void set(std::uint32_t cell, float metres) { quarters_[cell] = static_cast<std::uint16_t>(metres * 4.0F); }

private:
    std::vector<std::uint16_t> quarters_;
};

}  // namespace vw::nature
