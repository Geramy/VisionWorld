#pragma once

#include <VWShared/Hud/HudPoints.hpp>

#include <compare>
#include <cstdint>
#include <string>

namespace vw::client {

/// Who hung something into the view.
struct HudOwner {
    /// 0 is the system, which nobody else can pass for.
    std::uint64_t object = 0;

    [[nodiscard]] bool is_system() const { return object == 0; }
    [[nodiscard]] auto operator<=>(const HudOwner&) const = default;
};

/// Something flat that hangs at a point of the view. Each owner has its own names.
struct HudItem {
    std::string name;
    HudOwner owner{};
    HudPoint point = HudPoint::TopLeft;
    float half_width_metres = 0.0F;
    float half_height_metres = 0.0F;
    /// Where the layout has a row, it stands there and not at its point.
    bool is_in_row = false;
    /// What it takes of the row, if that is less than its width. The larger it gets beyond
    /// this, the higher it rises, until it stands above the row.
    float half_row_metres = 0.0F;
    /// For messages: the row is awake while they hang there.
    bool wakes_row = false;
    /// The highest comes first at a point, after the system's.
    int importance = 0;
    /// For warnings: comes before all others, and stays when there is little room or the
    /// player hides everything. Only the system's items can.
    bool always_shown = false;
};

}  // namespace vw::client
