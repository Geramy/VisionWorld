#include <VWPhysics/Bodies/BodyTable.hpp>

namespace vw::physics {

std::uint32_t BodyTable::add(const Body& body, const Stand& stand, const Flight& flight) {
    std::uint32_t slot = 0;
    if (free_.empty()) {
        slot = slots();
        bodies.push_back(body);
        stands.push_back(stand);
        flights.push_back(flight);
        gains.emplace_back();
    } else {
        slot = free_.back();
        free_.pop_back();
        bodies[slot] = body;
        stands[slot] = stand;
        flights[slot] = flight;
        gains[slot] = {};
    }
    book_.add(body.card.body, slot);
    return slot;
}

void BodyTable::remove(std::uint32_t slot) {
    book_.remove(bodies[slot].card.body);
    bodies[slot] = {};
    free_.push_back(slot);
}

BodyView BodyTable::view(std::uint32_t slot) const {
    const auto& body = bodies[slot];
    const auto& stand = stands[slot];
    const auto& flight = flights[slot];
    return {body.card,   stand.place, stand.turn,     flight.speed,
            flight.spin, body.kilograms, body.is_asleep, body.shape};
}

}  // namespace vw::physics
