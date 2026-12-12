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

std::optional<HudPlace> HudBoard::place_of(std::string_view name, HudOwner owner) const {
    const auto found = std::ranges::find_if(hung_, [&](const Hung& hung) {
        return hung.item.owner == owner && hung.item.name == name;
    });
    if (found == hung_.end() || !found->pitch) {
        return std::nullopt;
    }
    const auto& spot = HudSpots::at(found->item.point);
    return HudPlace{spot.yaw, *found->pitch, spot.metres};
}

std::vector<HudBoard::Hung>::iterator HudBoard::find(std::string_view name, HudOwner owner) {
    return std::ranges::find_if(hung_, [&](const Hung& hung) {
        return hung.item.owner == owner && hung.item.name == name;
    });
}

void HudBoard::line_up() {
    std::array<float, HudPoints::kCount> taken{};
    for (auto& [item, pitch] : hung_) {
        pitch.reset();
        if (!is_shown_ && !is_always_shown(item)) {
            continue;
        }
        const auto& spot = HudSpots::at(item.point);
        const auto half_width = std::atan(item.half_width_metres / spot.metres);
        const auto half_height = std::atan(item.half_height_metres / spot.metres);
        auto& used = taken[static_cast<std::size_t>(item.point)];
        const auto room = std::abs(spot.end - spot.begin) - used;
        const auto has_room = half_width <= spot.half_width && 2.0F * half_height <= room;
        if (!has_room && !is_always_shown(item)) {
            continue;
        }
        pitch = spot.begin + std::copysign(used + half_height, spot.end - spot.begin);
        used += 2.0F * half_height + HudSpots::kGap;
    }
}

}  // namespace vw::client
