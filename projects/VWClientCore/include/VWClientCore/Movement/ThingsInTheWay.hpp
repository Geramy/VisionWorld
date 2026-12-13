#pragma once

#include <VWClientCore/Movement/IObstacles.hpp>
#include <VWPhysics/Walking/PersonSize.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::client {

/// Keeps a walker out of the things that the physics knows, and carries them on top of
/// things. The physics has some place near the player at its north pole, so that up is the
/// same for both, and keeps it when the scene moves along.
class ThingsInTheWay : public IObstacles<ThingsInTheWay> {
public:
    /// `world` must outlive this.
    explicit ThingsInTheWay(const physics::WorldState& world) : world_(world) {}

    /// The scene of the walker begins there, seen from the pole of the physics.
    void begin_at(const wire::Vec3& scene) { scene_ = scene; }
    /// Where something is that stands so far from the pole.
    [[nodiscard]] static globe::Place near_pole(const wire::Vec3& place);
    /// Where the physics has a place of the walker.
    [[nodiscard]] globe::Place in_physics(const wire::Vec3& place) const;

private:
    friend IObstacles<ThingsInTheWay>;

    [[nodiscard]] LevelStep do_allowed(const wire::Vec3& feet, const LevelStep& step,
                                       float scale) const;
    [[nodiscard]] std::optional<float> do_floor_at(const wire::Vec3& feet, float land,
                                                   float scale) const;
    [[nodiscard]] float do_room_above(const wire::Vec3& feet, float metres, float scale) const;

    const physics::WorldState& world_;
    wire::Vec3 scene_{};
};

}  // namespace vw::client
