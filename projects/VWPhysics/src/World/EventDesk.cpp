#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/World/EventDesk.hpp>

namespace vw::physics {
namespace {

constexpr BodyCard kGroundCard{kGround, {}, 0};

struct Impact {
    /// Where it was strongest, from the middle of a.
    Real3 arm;
    float strength = 0.0F;
    float speed = 0.0F;
};

[[nodiscard]] Impact impact_of(const Manifold& manifold) {
    Impact impact;
    float most = 0.0F;
    for (std::uint32_t i = 0; i < manifold.count; ++i) {
        const auto& point = manifold.points[i];
        if (point.strongest <= 0.0F) {
            continue;
        }
        impact.strength += point.strongest;
        impact.speed = -point.apart > impact.speed ? -point.apart : impact.speed;
        if (point.strongest > most) {
            most = point.strongest;
            impact.arm = point.arm;
        }
    }
    return impact;
}

[[nodiscard]] TouchEnded end_of(const BodyTable& table, const Pair& pair) {
    return {table.bodies[pair.a].card, table.bodies[pair.b].card};
}

}  // namespace

void EventDesk::ended(const BodyTable& table, const Pair& pair) {
    events_.emplace_back(end_of(table, pair));
}

void EventDesk::look_at_touches(WorldMemory& memory, const SpareThreads& threads) {
    harvest_.gather(threads, memory.pairs.size(), events_,
                    [&](const Share& share, std::vector<Event>& events) {
                        look_at_pairs(memory, share, events);
                    });
    harvest_.gather(threads, memory.awake.size(), events_,
                    [&](const Share& share, std::vector<Event>& events) {
                        look_at_ground(memory, share, events);
                    });
}

void EventDesk::look_at_pairs(WorldMemory& memory, const Share& share,
                              std::vector<Event>& events) const {
    for (auto& pair : memory.pairs.pairs().subspan(share.first, share.size())) {
        const auto& manifold = memory.manifolds[pair.manifold];
        if (manifold.count == 0) {
            if (pair.is_touching) {
                pair.is_touching = false;
                events.emplace_back(end_of(memory.table, pair));
            }
            continue;
        }
        const auto impact = impact_of(manifold);
        if (impact.strength <= 0.0F) {
            continue;
        }
        const auto& a = memory.table.bodies[pair.a];
        const auto& b = memory.table.bodies[pair.b];
        if (!pair.is_touching) {
            pair.is_touching = true;
            events.emplace_back(TouchBegan{a.card, b.card});
        }
        if (impact.speed > hit_speed_) {
            events.emplace_back(Hit{a.card, b.card,
                                    moved_on(memory.table.stands[pair.a].place, impact.arm),
                                    manifold.normal, impact.speed, impact.strength, a.material,
                                    b.material});
        }
    }
}

void EventDesk::look_at_ground(WorldMemory& memory, const Share& share,
                               std::vector<Event>& events) const {
    for (const auto slot : std::span{memory.awake}.subspan(share.first, share.size())) {
        auto& body = memory.table.bodies[slot];
        if (!body.is_free()) {
            continue;
        }
        bool is_on_ground = body.is_on_ground && body.ground_count > 0;
        const bool was_on_ground = body.is_on_ground;
        Impact hardest;
        Real3 direction;
        const auto manifolds = memory.ground_manifolds.of(body.ground_row).first(body.ground_count);
        for (const auto& manifold : manifolds) {
            const auto impact = impact_of(manifold);
            is_on_ground = is_on_ground || impact.strength > 0.0F;
            if (impact.speed > hardest.speed) {
                hardest = impact;
                direction = -manifold.normal;
            }
        }
        body.is_on_ground = is_on_ground;
        if (is_on_ground && !was_on_ground) {
            events.emplace_back(TouchBegan{body.card, kGroundCard});
        } else if (was_on_ground && !is_on_ground) {
            events.emplace_back(TouchEnded{body.card, kGroundCard});
        }
        if (hardest.speed > hit_speed_) {
            events.emplace_back(Hit{body.card, kGroundCard,
                                    moved_on(memory.table.stands[slot].place, hardest.arm),
                                    direction, hardest.speed, hardest.strength, body.material,
                                    ground_material_});
        }
    }
}

}  // namespace vw::physics
