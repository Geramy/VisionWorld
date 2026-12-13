#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <cstddef>
#include <optional>

namespace vw::scan {

/// From where a thing has been photographed: twelve directions around it at three heights.
/// All places are in metres, y is up.
class ViewRing {
public:
    static constexpr std::size_t kDirections = 12;
    static constexpr std::size_t kHeights = 3;

    struct Place {
        std::size_t height = 0;
        std::size_t direction = 0;

        friend constexpr bool operator==(const Place&, const Place&) = default;
    };

    /// `distance` is how far away the person should stand from the middle.
    ViewRing(const avatar::Vector3& middle, float distance);

    /// Which place a camera is at. Nothing when it is right above, below or inside the thing.
    [[nodiscard]] std::optional<Place> place_of(const avatar::Vector3& camera) const;

    /// Counts a picture. True when nothing was photographed from there before.
    bool add_picture(const avatar::Vector3& camera);

    [[nodiscard]] bool has(const Place& place) const;
    [[nodiscard]] std::size_t covered() const;
    [[nodiscard]] bool is_complete() const { return covered() == kDirections * kHeights; }

    /// Where to hang the marker of a place.
    [[nodiscard]] avatar::Vector3 marker(const Place& place) const;

    /// The missing place with the shortest way from here.
    [[nodiscard]] std::optional<Place> nearest_missing(const avatar::Vector3& camera) const;

private:
    avatar::Vector3 middle_;
    float distance_;
    std::array<std::array<bool, kDirections>, kHeights> seen_{};
};

}  // namespace vw::scan
