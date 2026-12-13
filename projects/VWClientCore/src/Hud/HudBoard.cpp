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
    if (found == hung_.end() || !found->pitch) {
        return std::nullopt;
    }
    const auto& spot = layout_.at(found->item.point);
    const Measure measure{layout_.is_flat};
    const auto to_side =
        measure.to_angle(measure.of_angle(frame_.side - layout_.inset(found->item.point)) -
                         measure.of_thing(found->item.half_width_metres, spot.metres));
    const auto yaw = spot.side == HudSpot::Side::Middle ? 0.0F
                     : spot.side == HudSpot::Side::Left ? to_side
                                                        : -to_side;
    return HudPlace{yaw, *found->pitch, spot.metres};
}

std::vector<HudBoard::Hung>::iterator HudBoard::find(std::string_view name, HudOwner owner) {
    return std::ranges::find_if(hung_, [&](const Hung& hung) {
        return hung.item.owner == owner && hung.item.name == name;
    });
}

void HudBoard::line_up() {
    const Measure measure{layout_.is_flat};
    std::array<float, HudPoints::kCount> taken{};
    for (auto& [item, pitch] : hung_) {
        pitch.reset();
        if (!is_shown_ && !is_always_shown(item)) {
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
        pitch = measure.to_angle(begin + std::copysign(used + half_height, spot.end - spot.begin));
        used += 2.0F * half_height + measure.of_angle(layout_.gap);
    }
}

}  // namespace vw::client
