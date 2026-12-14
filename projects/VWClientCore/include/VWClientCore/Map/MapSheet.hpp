#pragma once

#include <VWClientCore/Map/MapLens.hpp>
#include <VWClientCore/World/SceneMove.hpp>

#include <cstddef>
#include <optional>

namespace vw::client {

/// Decides when the land on a map must be drawn anew. The drawing is a square sheet,
/// larger than the map, so the player can walk on it for a while.
class MapSheet {
public:
    /// A pixel for every metre, which is about what eyes can tell apart on the map.
    static constexpr std::size_t kPixelsPerSide = 512;
    static constexpr float kMetres = 1'024.0F;
    static constexpr float kPixelMetres = kMetres / static_cast<float>(kPixelsPerSide);
    /// While land keeps arriving, or someone reshapes it, this is often enough.
    static constexpr float kPauseSeconds = 0.5F;

    /// Call once a frame with the middle of the map. `has_new_land` tells whether the
    /// land differs from the last call. True when the sheet must be drawn now, around
    /// middle().
    [[nodiscard]] bool update(const MapLens::Place& middle, float reach, bool has_new_land,
                              float seconds);

    [[nodiscard]] const MapLens::Place& middle() const { return *middle_; }

    /// The drawing shows the same land in a scene that begins somewhere else.
    void carry(const SceneMove& move);

    /// Where a place is on the sheet, from 0 to 1 towards +x and +z.
    [[nodiscard]] MapLens::Place on_sheet(const MapLens::Place& place) const;

private:
    [[nodiscard]] bool covers(const MapLens::Place& middle, float reach) const;

    std::optional<MapLens::Place> middle_;
    bool is_outdated_ = false;
    float seconds_since_drawn_ = 0.0F;
};

}  // namespace vw::client
