#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/PlayerRound.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// Decides in which colors a player's clothes come, until players choose for themselves.
/// Everybody sees the same, and it never changes for a player. Whoever looks like them in
/// the next round wears other colors.
class Outfit {
public:
    /// `look` is a number of its own for each of the cast.
    constexpr Outfit(PlayerId player, std::uint64_t look)
        : round_(PlayerRound::of(player).number), look_(look) {}

    /// One of `count` dyes for a piece of clothing. There must be at least one.
    [[nodiscard]] constexpr std::size_t pick(std::size_t piece, std::size_t count) const {
        // After all dyes had their turn, the pieces are put together in another way.
        const auto turn = body::trait_bits(look_, static_cast<std::uint32_t>(round_ / count));
        const auto start = body::trait_bits(turn, static_cast<std::uint32_t>(piece)) % count;
        return (start + round_) % count;
    }

private:
    std::uint64_t round_;
    std::uint64_t look_;
};

}  // namespace vw::client
