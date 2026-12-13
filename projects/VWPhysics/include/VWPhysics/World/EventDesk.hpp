#pragma once

#include <VWPhysics/Backends/Harvest.hpp>
#include <VWPhysics/Registry/Events.hpp>
#include <VWPhysics/World/Settings.hpp>
#include <VWPhysics/World/WorldMemory.hpp>

#include <span>
#include <vector>

namespace vw::physics {

/// Writes down what happened in a step, in an order that is the same on every machine.
class EventDesk {
public:
    explicit EventDesk(const Settings& settings)
        : hit_speed_(settings.hit_speed), ground_material_(settings.ground) {}

    /// Looks at all touches after the solver.
    void look_at_touches(WorldMemory& memory, const SpareThreads& threads);
    void ended(const BodyTable& table, const Pair& pair);
    void fell_asleep(const BodyCard& body) { events_.emplace_back(FellAsleep{body}); }
    void woke_up(const BodyCard& body) { events_.emplace_back(WokeUp{body}); }

    [[nodiscard]] std::span<const Event> events() const { return events_; }
    void clear() { events_.clear(); }

private:
    void look_at_pairs(WorldMemory& memory, const Share& share, std::vector<Event>& events) const;
    void look_at_ground(WorldMemory& memory, const Share& share, std::vector<Event>& events) const;

    float hit_speed_;
    MaterialId ground_material_;
    std::vector<Event> events_;
    Harvest<Event> harvest_;
};

}  // namespace vw::physics
