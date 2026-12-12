#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace vw {

/// A place in a player's own view where something can hang. Only that player sees it.
enum class HudPoint : std::uint8_t {
    TopLeft,
    TopCenter,
    TopRight,
    Left,
    Right,
    BottomLeft,
    BottomCenter,
    BottomRight,
};

/// The names that scripts and settings use.
class HudPoints {
public:
    static constexpr std::size_t kCount = 8;

    /// Empty for an unknown name.
    [[nodiscard]] static std::optional<HudPoint> named(std::string_view name);
    [[nodiscard]] static std::string_view name_of(HudPoint point);

private:
    static constexpr std::array<std::string_view, kCount> kNames{
        "top_left", "top_center",  "top_right",     "left",
        "right",    "bottom_left", "bottom_center", "bottom_right"};
};

}  // namespace vw
