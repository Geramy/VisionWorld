#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// Players who came one after the other, and who often stand together. Looks are dealt
/// out to a round like cards, so that no two in it are alike.
struct PlayerRound {
    /// Not the size of the cast, or everybody would change when one joins it.
    static constexpr std::size_t kSeats = 8;

    std::uint64_t number;
    std::size_t seat;

    [[nodiscard]] static constexpr PlayerRound of(PlayerId player) {
        const auto id = static_cast<std::uint64_t>(player);
        return {id / kSeats, static_cast<std::size_t>(id % kSeats)};
    }
};

}  // namespace vw::client
