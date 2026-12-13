#pragma once

#include <VWClientCore/Movement/IObstacles.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWPhysics/Walking/Mover.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWShared/Globe/Place.hpp>

#include <optional>

namespace vw::client {

/// Keeps a walker out of the things that the physics knows, and carries them on top of
/// things. The walker counts in the scene, and the physics in the axes of the planet.
class ThingsInTheWay : public IObstacles<ThingsInTheWay> {
public:
    /// `world` must outlive this.
    explicit ThingsInTheWay(const physics::WorldState& world) : world_(world) {}

    /// The walker counts in this scene from now on.
    void see_from(const Scene& scene) { scene_ = scene; }

private:
    friend IObstacles<ThingsInTheWay>;

    [[nodiscard]] LevelStep do_allowed(const wire::Vec3& feet, const LevelStep& step,
                                       float scale) const;
    [[nodiscard]] std::optional<float> do_floor_at(const wire::Vec3& feet, float land,
                                                   float scale) const;
    [[nodiscard]] float do_room_above(const wire::Vec3& feet, float metres, float scale) const;

    [[nodiscard]] physics::Mover mover(float scale) const;

    const physics::WorldState& world_;
    Scene scene_;
};

}  // namespace vw::client
