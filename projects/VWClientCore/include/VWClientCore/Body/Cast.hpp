#pragma once

#include <VWClientCore/Body/Outfit.hpp>
#include <VWClientCore/Body/PlayerRound.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace vw::client {

/// Decides which of the people that came with the app a player looks like, until players
/// choose for themselves. Everybody sees the same, whatever order the people are in.
/// Players of one round look different; see PlayerRound.
class Cast {
public:
    void add(std::string_view name);

    [[nodiscard]] std::size_t size() const { return names_.size(); }

    /// Counts in the order of add(). Somebody must have been added.
    [[nodiscard]] std::size_t pick(PlayerId player);
    [[nodiscard]] Outfit outfit(PlayerId player) { return {player, names_[pick(player)]}; }

private:
    using Round = std::array<std::size_t, PlayerRound::kSeats>;

    [[nodiscard]] Round deal(std::uint64_t number) const;

    std::vector<std::uint64_t> names_;
    std::unordered_map<std::uint64_t, Round> dealt_;
};

}  // namespace vw::client
