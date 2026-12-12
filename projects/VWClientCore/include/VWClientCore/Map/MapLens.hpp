#pragma once

namespace vw::client {

/// A place on a round map, seen from its middle. The rim is at distance 1.
struct MapPoint {
    float right = 0.0F;
    float up = 0.0F;
};

/// Which part of the world a round map shows and which way it is turned. Places in
/// the world are metres from the origin that is drawn at the centre.
class MapLens {
public:
    struct Place {
        float x = 0.0F;
        float z = 0.0F;
    };

    /// Looks down at `middle`. The direction `yaw` is up; 0 is north, towards -z, and
    /// it grows to the left. The rim lies `reach` metres away.
    MapLens(const Place& middle, float yaw, float reach);

    [[nodiscard]] MapPoint to_map(const Place& place) const;
    [[nodiscard]] Place to_world(const MapPoint& point) const;

    /// Where north is on the rim.
    [[nodiscard]] MapPoint north() const { return {sine_, cosine_}; }
    [[nodiscard]] float reach() const { return reach_; }

private:
    Place middle_;
    float cosine_;
    float sine_;
    float reach_;
};

}  // namespace vw::client
