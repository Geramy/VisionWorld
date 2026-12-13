#pragma once

#include <VWShared/Globe/Vector.hpp>

#include <array>
#include <cstdint>
#include <utility>

namespace vw::globe {

/// How the six patches hang together into which PieceId divides the planet. Only PieceId
/// needs this: nothing in the world depends on patches, and nobody can tell where one ends.
struct PatchNet {
    static constexpr std::uint8_t kPatches = 6;

    /// The sides of a patch or a piece, in the order in which one walks around it: where
    /// rows begin, where columns end, where rows end, where columns begin.
    enum class Side : std::uint8_t { FirstRow, LastColumn, LastRow, FirstColumn };
    static constexpr std::array<Side, 4> kSides{Side::FirstRow, Side::LastColumn, Side::LastRow,
                                                Side::FirstColumn};

    /// Directions from the centre of the planet: through the middle of the patch, and the
    /// ways in which columns and rows are counted. Each is an axis of the planet.
    struct Frame {
        Vector middle;
        Vector column;
        Vector row;
    };
    static constexpr std::array<Frame, kPatches> kFrames{{{{1, 0, 0}, {0, 0, -1}, {0, -1, 0}},
                                                          {{-1, 0, 0}, {0, 0, 1}, {0, -1, 0}},
                                                          {{0, 1, 0}, {1, 0, 0}, {0, 0, 1}},
                                                          {{0, -1, 0}, {1, 0, 0}, {0, 0, -1}},
                                                          {{0, 0, 1}, {1, 0, 0}, {0, -1, 0}},
                                                          {{0, 0, -1}, {-1, 0, 0}, {0, -1, 0}}}};

    /// The way out over a side, in columns and rows.
    [[nodiscard]] static constexpr std::pair<std::int64_t, std::int64_t> way_out(Side side) {
        return turned(static_cast<int>(side), 0, -1);
    }
    /// A way in columns and rows, turned by so many quarters of a circle.
    [[nodiscard]] static constexpr std::pair<std::int64_t, std::int64_t> turned(int quarters,
                                                                                std::int64_t column,
                                                                                std::int64_t row) {
        switch (quarters & 3) {
            case 1: return {-row, column};
            case 2: return {-column, -row};
            case 3: return {row, -column};
            default: return {column, row};
        }
    }

    /// What lies beyond a side of a patch, and by how many quarters a way in columns and rows
    /// has to be turned to be the same way there.
    struct Neighbour {
        std::uint8_t patch = 0;
        int quarters = 0;
    };
    [[nodiscard]] static constexpr Neighbour beyond(std::uint8_t patch, Side side) {
        const auto out = facing(kFrames[patch], side);
        for (std::uint8_t other = 0; other < kPatches; ++other) {
            if (kFrames[other].middle == out) {
                // Who leaves over a side goes on towards what was below them before.
                const auto ahead = kFrames[patch].middle * -1.0;
                for (const auto heading : kSides) {
                    if (facing(kFrames[other], heading) == ahead) {
                        return {other, (static_cast<int>(heading) - static_cast<int>(side)) & 3};
                    }
                }
            }
        }
        return {};
    }

private:
    static constexpr Vector facing(const Frame& frame, Side side) {
        const auto [column, row] = way_out(side);
        return frame.column * static_cast<double>(column) + frame.row * static_cast<double>(row);
    }
};

}  // namespace vw::globe
