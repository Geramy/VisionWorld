#pragma once

#include <VWShared/Packets/Objects/VWThingsPacket.hpp>
#include <VWShared/Things/Thing.hpp>
#include <VWShared/Things/ThingSquare.hpp>

#include <cstdint>
#include <map>
#include <memory>
#include <vector>

namespace vw::client {

/// The things around the player that the server told about.
class KnownThings {
public:
    /// Sorted by id. It never changes; a newer one takes its place.
    using Things = std::shared_ptr<const std::vector<things::Thing>>;
    /// Squares without things are missing.
    using Squares = std::map<things::ThingSquare, Things>;

    void operator()(const packets::VWThingsPacket& packet);

    [[nodiscard]] const Squares& squares() const { return squares_; }
    /// Grows with every change to squares().
    [[nodiscard]] std::uint64_t change_count() const { return change_count_; }

    /// Null when there is none near the player.
    [[nodiscard]] const things::Thing* find(ThingId id) const { return find_in(squares_, id); }
    [[nodiscard]] static const things::Thing* find_in(const Squares& squares, ThingId id);

private:
    Squares squares_;
    std::uint64_t change_count_ = 0;
};

}  // namespace vw::client
