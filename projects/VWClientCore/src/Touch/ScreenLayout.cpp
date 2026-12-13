#include <VWClientCore/Touch/ScreenLayout.hpp>

#include <VWClientCore/Map/MapLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>
#include <VWClientCore/Options/OptionBoard.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

/// Turns points of the screen into angles of the view.
class Ruler {
public:
    explicit Ruler(const ScreenEye& eye) : screen_(eye.screen()), unit_(eye.points_per_unit()) {}

    /// How far above the middle a line is that is so many points from the top.
    [[nodiscard]] float up(float from_top) const {
        return std::atan((screen_.height / 2.0F - from_top) / unit_);
    }
    /// How far beside the middle one is that is so many points from the side.
    [[nodiscard]] float aside(float from_side) const {
        return std::atan((screen_.width / 2.0F - from_side) / unit_);
    }
    /// How far away something has to be to look this large.
    [[nodiscard]] float metres_for(float metres, float points) const {
        return metres * unit_ / points;
    }

private:
    const ScreenShape& screen_;
    float unit_;
};

}  // namespace

ScreenLayout ScreenLayout::of(const ScreenEye& eye) {
    using Side = HudSpot::Side;
    const Ruler ruler{eye};
    const auto& screen = eye.screen();
    const auto margin = std::max(screen.safe_left, screen.safe_right) + kMarginPoints;
    const auto top = std::max(screen.safe_top + kMarginBelowSystem, kMarginPoints);
    const auto bottom = screen.height - screen.safe_bottom - kMarginPoints;
    const auto buttons = ruler.metres_for(SideButtons::kRadiusMetres, kButtonPoints);
    const auto map = ruler.metres_for(MapLook::kRadiusMetres, kMapPoints);
    // See TroubleSign.swift: text there is as large as on a page.
    const auto signs = ruler.metres_for(1.5F / 1360.0F, 1.0F);

    // Four options and one for more fit on the lowest screen.
    const auto option_points = std::min(kOptionScale, (bottom - top) / OptionLook{.rows = 5}.height());

    ScreenLayout screen_layout{
        .layout = {.spots = {},
                   .is_flat = true,
                   .gap = std::atan(kGapPoints / eye.points_per_unit()),
                   .option_radians_per_point = option_points / eye.points_per_unit()},
        .frame = {.side = ruler.aside(margin), .top = ruler.up(top), .bottom = ruler.up(bottom)}};
    auto& layout = screen_layout.layout;
    const auto put = [&](HudPoint point, Side side, bool is_from_top, float metres) {
        const auto [begin, end] = is_from_top ? std::pair{top, bottom} : std::pair{bottom, top};
        layout.spots[static_cast<std::size_t>(point)] = {.side = side,
                                                         .half_width = screen_layout.frame.side,
                                                         .begin = ruler.up(begin),
                                                         .end = ruler.up(end),
                                                         .metres = metres};
    };
    put(HudPoint::Left, Side::Left, true, buttons);
    put(HudPoint::Right, Side::Right, true, buttons);
    put(HudPoint::TopLeft, Side::Left, true, map);
    put(HudPoint::TopRight, Side::Right, true, map);
    put(HudPoint::BottomLeft, Side::Left, false, map);
    put(HudPoint::BottomRight, Side::Right, false, map);
    put(HudPoint::TopCenter, Side::Middle, true, signs);
    put(HudPoint::BottomCenter, Side::Middle, false, signs);

    const auto widest_gap = [&](std::size_t things) {
        const auto count = static_cast<float>(things);
        return (screen.width - 2.0F * margin - count * 2.0F * kButtonPoints) / (count - 1.0F);
    };
    layout.has_microphone_in_row = widest_gap(kThingsInRow) >= kSmallestGapPoints;
    const auto gap = std::min(
        kGapPoints, widest_gap(layout.has_microphone_in_row ? kThingsInRow : kThingsInRow - 1));
    layout.row = HudRow{.pitch = ruler.up(bottom - kButtonPoints),
                        .rise = 0.0F,
                        .gap = std::atan(gap / eye.points_per_unit()),
                        .metres = buttons};
    layout.spots[static_cast<std::size_t>(HudPoint::BottomCenter)].begin =
        ruler.up(bottom - 2.0F * kButtonPoints - kGapPoints);
    return screen_layout;
}

}  // namespace vw::client
