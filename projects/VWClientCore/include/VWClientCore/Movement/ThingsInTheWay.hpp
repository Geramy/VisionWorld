#pragma once

#include <VWClientCore/Movement/IObstacles.hpp>
#include <VWPhysics/Walking/PersonSize.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::client {

/// Keeps a walker out of the things that the physics knows, and carries them on top of
/// things. The physics has the place where the player entered the world at its north pole,
/// so that up is the same for both.
class ThingsInTheWay : public IObstacles<ThingsInTheWay> {
public:
    /// `world` must outlive this.
    explicit ThingsInTheWay(const physics::WorldState& world) : world_(world) {}

    /// Where the physics has a place of the walker.
    [[nodiscard]] static globe::Place in_physics(const wire::Vec3& place);

private:
    friend IObstacles<ThingsInTheWay>;

    [[nodiscard]] LevelStep do_allowed(const wire::Vec3& feet, const LevelStep& step,
                                       float scale) const;
    [[nodiscard]] std::optional<float> do_floor_at(const wire::Vec3& feet, float land,
                                                   float scale) const;
    [[nodiscard]] float do_room_above(const wire::Vec3& feet, float metres, float scale) const;

    const physics::WorldState& world_;
};

}  // namespace vw::client
