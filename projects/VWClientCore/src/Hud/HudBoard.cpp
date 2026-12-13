#include <VWClientCore/Hud/HudBoard.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <tuple>

namespace vw::client {
namespace {

bool is_always_shown(const HudItem& item) {
    return item.always_shown && item.owner.is_system();
}

bool comes_first(const HudItem& a, const HudItem& b) {
    const auto rank = [](const HudItem& item) {
        return std::tuple{!is_always_shown(item), !item.owner.is_system(), -item.importance};
    };
    return rank(a) < rank(b);
}

/// Adds up sizes on a screen, or the angles at which they appear around a headset. On a
/// screen the same angle is longer the further it is from the middle.
struct Measure {
    bool is_flat;

    [[nodiscard]] float of_angle(float angle) const { return is_flat ? std::tan(angle) : angle; }
    [[nodiscard]] float to_angle(float length) const { return is_flat ? std::atan(length) : length; }
    [[nodiscard]] float of_thing(float metres, float distance) const {
        return is_flat ? metres / distance : std::atan(metres / distance);
    }
};

}  // namespace

void HudBoard::put(const HudItem& item) {
    if (const auto old = find(item.name, item.owner); old != hung_.end()) {
        if (!comes_first(item, old->item) && !comes_first(old->item, item)) {
            // Something that only looks new now must not change places with others.
            old->item = item;
            line_up();
            return;
        }
        hung_.erase(old);
    }
    const auto next = std::ranges::find_if(
        hung_, [&](const Hung& other) { return comes_first(item, other.item); });
    hung_.insert(next, Hung{item, std::nullopt});
    line_up();
}

void HudBoard::take_off(std::string_view name, HudOwner owner) {
    if (const auto found = find(name, owner); found != hung_.end()) {
        hung_.erase(found);
        line_up();
    }
}

void HudBoard::show(bool is_shown) {
    if (is_shown_ != is_shown) {
        is_shown_ = is_shown;
        line_up();
    }
}

void HudBoard::fit(const HudFrame& frame) {
    if (frame_ != frame) {
        frame_ = frame;
        line_up();
    }
}

void HudBoard::lay_out(const HudLayout& layout, const HudFrame& frame) {
    layout_ = layout;
    frame_ = frame;
    line_up();
}

std::optional<HudPlace> HudBoard::place_of(std::string_view name, HudOwner owner) const {
    const auto found = std::ranges::find_if(hung_, [&](const Hung& hung) {
        return hung.item.owner == owner && hung.item.name == name;
    });
    return found != hung_.end() ? found->place : std::nullopt;
}

bool HudBoard::wakes_row() const {
    return std::ranges::any_of(
        hung_, [](const Hung& hung) { return hung.item.wakes_row && hung.place.has_value(); });
}

std::vector<HudBoard::Hung>::iterator HudBoard::find(std::string_view name, HudOwner owner) {
    return std::ranges::find_if(hung_, [&](const Hung& hung) {
        return hung.item.owner == owner && hung.item.name == name;
    });
}

bool HudBoard::may_show(const HudItem& item) const {
    return is_shown_ || is_always_shown(item);
}

void HudBoard::line_up() {
    for (auto& hung : hung_) {
        hung.place.reset();
    }
    line_up_points();
    if (layout_.row) {
        line_up_row(*layout_.row);
    }
}

void HudBoard::line_up_points() {
    const Measure measure{layout_.is_flat};
    std::array<float, HudPoints::kCount> taken{};
    for (auto& [item, place] : hung_) {
        if (!may_show(item) || is_in_row(item)) {
            continue;
        }
        const auto& spot = layout_.at(item.point);
        const auto half_width = std::atan(item.half_width_metres / spot.metres);
        const auto half_height = measure.of_thing(item.half_height_metres, spot.metres);
        auto& used = taken[static_cast<std::size_t>(item.point)];
        const auto begin = measure.of_angle(spot.begin);
        const auto end = measure.of_angle(std::clamp(spot.end, frame_.bottom, frame_.top));
        const auto room = std::max((end - begin) * std::copysign(1.0F, spot.end - spot.begin), 0.0F) - used;
        const auto has_room = half_width <= spot.half_width && 2.0F * half_height <= room;
        if (!has_room && !is_always_shown(item)) {
            continue;
        }
        const auto to_side =
            measure.to_angle(measure.of_angle(frame_.side) -
                             measure.of_thing(item.half_width_metres, spot.metres));
        place = HudPlace{
            .yaw = spot.side == HudSpot::Side::Middle ? 0.0F
                   : spot.side == HudSpot::Side::Left ? to_side
                                                      : -to_side,
            .pitch = measure.to_angle(begin + std::copysign(used + half_height, spot.end - spot.begin)),
            .metres = spot.metres,
            .follows = spot.follows};
        used += 2.0F * half_height + measure.of_angle(layout_.gap);
    }
}

void HudBoard::line_up_row(const HudRow& row) {
    /// A row may be made to fill a narrow screen exactly.
    constexpr float kRoundingError = 1e-4F;
    /// From the middle of the row.
    constexpr float kAboveRow = 3 * HudSpots::kDegree;
    const Measure measure{layout_.is_flat};
    const auto gap = measure.of_angle(row.gap);
    const auto half_in_row = [&](const HudItem& item) {
        return measure.of_thing(
            item.half_row_metres > 0.0F ? item.half_row_metres : item.half_width_metres, row.metres);
    };
    const auto side = measure.of_angle(frame_.side);
    /// Whatever is larger than its part of a row with a fixed end hangs above the other end.
    const auto hangs_above = [&](const HudItem& item) {
        return row.left_end && item.half_row_metres > 0.0F && item.half_height_metres > item.half_row_metres;
    };
    const auto room = side + (row.left_end ? measure.of_angle(*row.left_end) : side);
    std::vector<Hung*> standing;
    auto length = -gap;
    for (auto& hung : hung_) {
        if (is_in_row(hung.item) && may_show(hung.item) && hangs_above(hung.item)) {
            const auto half = measure.of_thing(hung.item.half_height_metres, row.metres);
            const auto aside = side - half;
            hung.place = HudPlace{
                .yaw = -measure.to_angle(aside),
                .pitch = measure.to_angle(measure.of_angle(row.pitch) + row.rise * side * side +
                                          measure.of_angle(kAboveRow) + half),
                .metres = row.metres,
                .follows = !layout_.is_flat};
            continue;
        }
        const auto wanted = gap + 2.0F * half_in_row(hung.item);
        const auto has_room = length + wanted <= room + kRoundingError;
        if (is_in_row(hung.item) && may_show(hung.item) && (has_room || is_always_shown(hung.item))) {
            standing.push_back(&hung);
            length += wanted;
        }
    }
    auto along = row.left_end ? -measure.of_angle(*row.left_end) : -length / 2.0F;
    for (auto* hung : standing) {
        const auto half = half_in_row(hung->item);
        const auto half_height = measure.of_thing(hung->item.half_height_metres, row.metres);
        const auto middle = along + half;
        const auto up = measure.of_angle(row.pitch) + row.rise * middle * middle;
        const auto larger = std::max(half_height / half - 1.0F, 0.0F);
        const auto risen = hung->item.half_row_metres > 0.0F ? std::min(larger, 1.0F) : 0.0F;
        const auto lowest = up - half + risen * (2.0F * half + gap);
        const auto half_width = measure.of_thing(hung->item.half_width_metres, row.metres);
        const auto furthest = std::max(measure.of_angle(frame_.side) - half_width, 0.0F);
        hung->place = HudPlace{
            .yaw = -measure.to_angle(std::clamp(middle, -furthest, furthest)),
            .pitch = measure.to_angle(risen > 0.0F ? lowest + half_height : up),
            .metres = row.metres,
            .follows = !layout_.is_flat,
            .roll = std::atan(2.0F * row.rise * middle / std::cos(up))};
        along += 2.0F * half + gap;
    }
}

}  // namespace vw::client
