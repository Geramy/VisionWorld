#pragma once

#include <VWBot/Town/TownPiece.hpp>

#include <algorithm>
#include <cstddef>

namespace vw::bot {

/// Whether a town has room for more, as a square of 32 m holds only 100 things of everybody.
class TownRoom {
public:
    /// Around a spot and not only there: a tree beside an edge has leaves beyond it.
    [[nodiscard]] static bool is_there(const TownPieces& pieces, float x, float z, std::size_t things) {
        constexpr float kAround = 1.5F;
        return is_in_square(pieces, x - kAround, z - kAround, things) &&
               is_in_square(pieces, x + kAround, z - kAround, things) &&
               is_in_square(pieces, x - kAround, z + kAround, things) &&
               is_in_square(pieces, x + kAround, z + kAround, things);
    }

private:
    static constexpr std::size_t kMost = 100;
    static constexpr float kSquare = 32.0F;

    [[nodiscard]] static bool is_in_square(const TownPieces& pieces, float x, float z, std::size_t things) {
        const auto square = [](float metres) { return static_cast<int>(metres / kSquare); };
        const auto there = std::ranges::count_if(pieces, [&](const TownPiece& piece) {
            const auto place = piece.pose.place.metres();
            return square(place.x) == square(x) && square(place.z) == square(z);
        });
        return static_cast<std::size_t>(there) + things <= kMost;
    }
};

}  // namespace vw::bot
