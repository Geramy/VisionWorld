#pragma once

#include <VWClientCore/Map/MapLens.hpp>

#include <VWClientCore/World/Scene.hpp>
#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// Which part of the world the large map shows. North is always up.
class MapView {
public:
    static constexpr float kNearestMetres = 150.0F;
    static constexpr float kFurthestMetres = 64'000.0F;
    /// Enough to see the surrounding cities and neighboring lands right away.
    static constexpr float kFirstMetres = 3'200.0F;

    explicit MapView(const wire::WorldPosition& middle, float reach = kFirstMetres)
        : middle_(middle), reach_(reach) {}

    [[nodiscard]] const wire::WorldPosition& middle() const { return middle_; }
    /// From the middle to the rim, in metres.
    [[nodiscard]] float reach() const { return reach_; }

    /// Moves the land on the map, as a hand would that holds it.
    void pull(const MapPoint& by);

    /// Twice as close for 2, and the middle stays where it is.
    void zoom(float factor);

    [[nodiscard]] wire::WorldPosition place_at(const MapPoint& point) const;

    /// For places in `scene`.
    [[nodiscard]] MapLens lens(const Scene& scene) const;

private:
    wire::WorldPosition middle_;
    float reach_;
};

}  // namespace vw::client
